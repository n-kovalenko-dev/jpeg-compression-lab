#pragma once

#include <array>

constexpr int BLOCK_SIZE = 8;

using Block = std::array<std::array<double, BLOCK_SIZE>, BLOCK_SIZE>;
using QuantizedBlock = std::array<std::array<int, BLOCK_SIZE>, BLOCK_SIZE>;

Block dct2D(const Block& input);
Block idct2D(const Block& input);

std::array<std::array<int, BLOCK_SIZE>, BLOCK_SIZE>
makeQuantizationMatrix(int quality);

QuantizedBlock quantize(
    const Block& block,
    const std::array<std::array<int, BLOCK_SIZE>, BLOCK_SIZE>& q
);

Block dequantize(
    const QuantizedBlock& block,
    const std::array<std::array<int, BLOCK_SIZE>, BLOCK_SIZE>& q
);
