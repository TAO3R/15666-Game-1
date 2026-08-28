#include <iostream>
#include <cassert>

#include <glm/glm.hpp>
#include "load_save_png.hpp"
#include "PPU466.hpp"

void print_palette(PPU466::Palette &p)
{
    std::cout << std::endl << "Printing a palette..." << std::endl;

    for (int i = 0; i < 4; i++)
    {
        std::printf("(%3d %3d %3d %3d) ", int(p[i].r), int(p[i].g), int(p[i].b), int(p[i].a));
        std::cout << std::endl;
    }

    // std::cout << "print_palette ends." << std::endl;
}

void print_palette_table(std::array< PPU466::Palette, 8 > &pt)
{
    for (auto p : pt)
    {
        print_palette(p);
    }
}

PPU466::Palette extract_palette(std::vector< glm::u8vec4 > &png, uint8_t index)
{
    // std::cout << "extract_palette begins." << std::endl;

    PPU466::Palette p;
    for (int i = 0; i < 4; i++)
    {
        p[i] = png[index * 4 + i];
    }

    assert(p.size() == 4 && "palette is not of size 4");

    // std::cout << "extract_palette ends." << std::endl;
    return p;
}

std::array< PPU466::Palette, 8 > extract_palette_table(std::vector< glm::u8vec4 > &png, uint8_t count)
{
    // std::cout << "extract_palette_table begins." << std::endl;

    assert(count <= 8 && "trying to create more than 8 palettes.");

    std::array< PPU466::Palette, 8 > pt;
    uint8_t i = 0;
    for (; i < count; i++)
    {
        pt[i] = extract_palette(png, i);
    }

    // zero initialize the rest
    while (i < 8)
    {
        for (int j = 0; j < 4; j++)
        {
            pt[i][j] = glm::u8vec4();
        }

        i++;
    }

    assert(pt.size() == 8 && "palette table is not of size 8");

    // std::cout << "extract_palette_table ends." << std::endl;
    return pt;
}

int find_color(PPU466::Palette &p, glm::u8vec4 &c)
{
    for (int i = 0; i < 4; i++)
    {
        if (p[i] == c) { return i; }
    }

    return -1;
}

void print_tile(PPU466::Tile &t)
{
    std::cout << "bit0:" << std::endl;
    for (int y = 8; y > 0; y--)
    {
        for (int x = 0; x < 8; x++)
        {
            std::cout << ((t.bit0[y - 1] >> (7 - x)) & 0b1) << " ";
        }

        std::cout << std::endl;
    }

    std::cout << "bit1:" << std::endl;
    for (int y = 8; y > 0; y--)
    {
        for (int x = 0; x < 8; x++)
        {
            std::cout << ((t.bit1[y - 1] >> (7 - x)) & 0b1) << " ";
        }

        std::cout << std::endl;
    }

    std::cout << std::endl;
}

void print_tile_table(std::array< PPU466::Tile, 16 * 16 > &tt, uint8_t from, uint8_t to)
{
    for (uint8_t i = from; i <= to; i++)
    {
        print_tile(tt[i]);
    }
}

PPU466::Tile extract_tile(std::vector< glm::u8vec4 > &png, uint32_t width, uint8_t index, PPU466::Palette &p)
{
    PPU466::Tile t;
    uint8_t bit0, bit1;

    for (uint8_t y = 0; y < 8; y++)
    {
        bit0 = 0, bit1 = 0;
        for (uint8_t x = 0; x < 8; x++)
        {
            // origin of the png is at buttom-left, and the buttom line is palette
            glm::u8vec4 c = png[width * (1 + y) + index * 8 + x];
            int idx = find_color(p, c);
            // std::cout << idx << " ";
            if (idx < 0) throw std::runtime_error("color not in palette");

            bit0 |= (idx & 0b01) << x;
            bit1 |= ((idx & 0b10) >> 1) << x;
        }

        t.bit0[y] = bit0;
        t.bit1[y] = bit1;

        // std::cout << std::endl;
    }

    // std::cout << std::endl;
    return t;
}

std::array< PPU466::Tile, 16 * 16 > extract_tile_table(std::vector< glm::u8vec4 > &png, uint32_t width, uint8_t count, std::array< PPU466::Palette, 8 > &pt)
{
    std::array< PPU466::Tile, 16 * 16 > tt;

    uint32_t i = 0;
    for (; i < count; i++)
    {
        tt[i] = extract_tile(png, width, uint8_t(i), pt[i]);
    }

    while (i < 16 * 16)
    {
        tt[i] = PPU466::Tile();
        i++;
    }

    return tt;
}

int main(int argc, char **argv)
{
    try
    {
        // load the png
        std::string filename;
        std::string arg;

        for (int argi = 0; argi < argc; argi++)
        {
           arg = argv[argi];
           if (arg == "-f")
            {
                if (argi + 1 < argc)
                {
                    filename = argv[argi + 1];
                    argi++;
                }
                else
                {
                    std::cerr << "Error: file not provided." << '\n';
                }
            }
        }

        glm::uvec2 size;
        std::vector< glm::u8vec4 > png;
        load_png(filename, &size, &png, LowerLeftOrigin);
        assert(png.size() && "No png data loaded.");

        // log
        std::cout << "png loaded with length: " << png.size() <<  std::endl;
        std::cout << "size of an element in the loaded png: " << sizeof(png[0]) <<  " bytes." << std::endl;
        std::cout << "size of the loaded png: width = " << size[0] << ", height = " << size[1] << std::endl;

        // extract palettes and print out
        std::array< PPU466::Palette, 8 > pt = extract_palette_table(png, 7);
        print_palette_table(pt);
        std::cout << std::endl;

        // extract tiles and print out
        std::array< PPU466::Tile, 16 * 16 > tt = extract_tile_table(png, size[0], 7, pt);
        print_tile_table(tt, 0, 6);

    }   // end of try
    catch(const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
    
    return 0;
    
}   // end of main