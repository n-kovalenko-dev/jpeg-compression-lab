#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct Image {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> pixels;

    std::uint8_t& at(int x, int y);
    std::uint8_t at(int x, int y) const;
};

Image loadPGM(const std::string& filename);
void savePGM(const Image& image, const std::string& filename);
