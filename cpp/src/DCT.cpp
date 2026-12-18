#include "DCT.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {
constexpr double PI = 3.141592653589793238462643383279502884;

constexpr int BASE_Q[8][8] = {
    {16, 11, 10, 16, 24,  40,  51,  61},
    {12, 12, 14, 19, 26,  58,  60,  55},
    {14, 13, 16, 24, 40,  57,  69,  56},
    {14, 17, 22, 29, 51,  87,  80,  62},
    {18, 22, 37, 56, 68, 109, 103,  77},
    {24, 35, 55, 64, 81, 104, 113,  92},
    {49, 64, 78, 87, 103, 121, 120, 101},
    {72, 92, 95, 98, 112, 100, 103,  99}
};

double c(int k) {
    return (k == 0) ? (1.0 / std::sqrt(2.0)) : 1.0;
}
}

Block dct2D(const Block& input) {
    Block output{};

    for (int u = 0; u < BLOCK_SIZE; ++u) {
        for (int v = 0; v < BLOCK_SIZE; ++v) {
            double sum = 0.0;

            for (int x = 0; x < BLOCK_SIZE; ++x) {
                for (int y = 0; y < BLOCK_SIZE; ++y) {
                    sum += input[x][y]
                        * std::cos(((2.0 * x + 1.0) * u * PI) / 16.0)
                        * std::cos(((2.0 * y + 1.0) * v * PI) / 16.0);
                }
            }

            output[u][v] = 0.25 * c(u) * c(v) * sum;
        }
    }

    return output;
}

Block idct2D(const Block& input) {
    Block output{};

    for (int x = 0; x < BLOCK_SIZE; ++x) {
        for (int y = 0; y < BLOCK_SIZE; ++y) {
            double sum = 0.0;

            for (int u = 0; u < BLOCK_SIZE; ++u) {
                for (int v = 0; v < BLOCK_SIZE; ++v) {
                    sum += c(u) * c(v) * input[u][v]
                        * std::cos(((2.0 * x + 1.0) * u * PI) / 16.0)
                        * std::cos(((2.0 * y + 1.0) * v * PI) / 16.0);
                }
            }

            output[x][y] = 0.25 * sum;
        }
    }

    return output;
}

std::array<std::array<int, BLOCK_SIZE>, BLOCK_SIZE>
makeQuantizationMatrix(int quality) {
    if (quality < 1 || quality > 100) {
        throw std::runtime_error("Quality must be in range 1..100.");
    }

    const int scale = (quality < 50)
        ? (5000 / quality)
        : (200 - 2 * quality);

    std::array<std::array<int, BLOCK_SIZE>, BLOCK_SIZE> q{};

    for (int i = 0; i < BLOCK_SIZE; ++i) {
        for (int j = 0; j < BLOCK_SIZE; ++j) {
            int value = (BASE_Q[i][j] * scale + 50) / 100;
            value = std::clamp(value, 1, 255);
            q[i][j] = value;
        }
    }

    return q;
}

QuantizedBlock quantize(
    const Block& block,
    const std::array<std::array<int, BLOCK_SIZE>, BLOCK_SIZE>& q
) {
    QuantizedBlock result{};

    for (int i = 0; i < BLOCK_SIZE; ++i) {
        for (int j = 0; j < BLOCK_SIZE; ++j) {
            result[i][j] = static_cast<int>(
                std::lround(block[i][j] / static_cast<double>(q[i][j]))
            );
        }
    }

    return result;
}

Block dequantize(
    const QuantizedBlock& block,
    const std::array<std::array<int, BLOCK_SIZE>, BLOCK_SIZE>& q
) {
    Block result{};

    for (int i = 0; i < BLOCK_SIZE; ++i) {
        for (int j = 0; j < BLOCK_SIZE; ++j) {
            result[i][j] =
                static_cast<double>(block[i][j]) * q[i][j];
        }
    }

    return result;
}
