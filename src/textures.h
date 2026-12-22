#pragma once
#include <vector>
#include <cstdint>
constexpr int TEX = 512, TEX_LAYERS = 10;
// Ground layers hold height, normal x, normal z, variation. Colour comes from the biome tables.
struct Textures { std::vector<uint8_t> noise, leaf, ground; };
Textures bakeTextures();
