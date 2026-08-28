#pragma once

#include <glm/glm.hpp>
#include <PPU466.hpp>

#include <string>

/**
 * Load and save binary files for tile and palette
 */

 PPU466::Tile load_tile(std::string filename);
 void save_tile(std::string filename);

 PPU466::Palette load_palette();
 void save_palette();