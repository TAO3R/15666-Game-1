#include <iostream>
#include <cassert>
#include <fstream>

#include <glm/glm.hpp>
#include "load_save_png.hpp"
#include "PPU466.hpp"
#include "read_write_chunk.hpp"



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

        {   // save png tp binary
            std::ofstream out("dist/asset.txt", std::ios::binary);
            write_chunk("aset", png, &out);
            out.close();
        }

    }   // end of try
    catch(const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
    
    return 0;
    
}   // end of main