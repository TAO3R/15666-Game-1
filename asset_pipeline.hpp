#pragma once

#include <glm/glm.hpp>
#include "PPU466.hpp"

/**
 * Load binary files for tile and palette
 */

void print_palette(PPU466::Palette &p);

void print_palette_table(std::array< PPU466::Palette, 8 > &pt);

PPU466::Palette extract_palette(std::vector< glm::u8vec4 > &png, uint8_t index);

std::array< PPU466::Palette, 8 > extract_palette_table(std::vector< glm::u8vec4 > &png, uint8_t count);

int find_color(PPU466::Palette &p, glm::u8vec4 &c);

void print_tile(PPU466::Tile &t);

void print_tile_table(std::array< PPU466::Tile, 16 * 16 > &tt, uint8_t from, uint8_t to);

PPU466::Tile extract_tile(std::vector< glm::u8vec4 > &png, uint32_t width, uint8_t index, PPU466::Palette &p);

std::array< PPU466::Tile, 16 * 16 > extract_tile_table(std::vector< glm::u8vec4 > &png, uint32_t width, uint8_t count, std::array< PPU466::Palette, 8 > &pt);
