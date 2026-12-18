#pragma once

#include "Image.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct CompressionStats {
    std::size_t originalBytes = 0;
    std::size_t compressedBytes = 0;
    std::uint64_t totalCoefficients = 0;
    std::uint64_t zeroCoefficients = 0;
};

struct EncodedData {
    int width = 0;
    int height = 0;
    int quality = 0;
    std::vector<std::uint8_t> payload;
    CompressionStats stats;
};

EncodedData encodeImage(const Image& image, int quality);
Image decodeImage(const EncodedData& encoded);

void saveJLC(const EncodedData& encoded, const std::string& filename);
EncodedData loadJLC(const std::string& filename);
