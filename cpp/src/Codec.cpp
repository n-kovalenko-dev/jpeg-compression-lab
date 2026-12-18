#include "Codec.hpp"
#include "DCT.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <type_traits>

namespace {

constexpr char MAGIC[4] = {'J', 'L', 'C', '1'};

constexpr std::array<std::pair<int, int>, 64> ZIGZAG = {{
    {0,0},
    {0,1},{1,0},
    {2,0},{1,1},{0,2},
    {0,3},{1,2},{2,1},{3,0},
    {4,0},{3,1},{2,2},{1,3},{0,4},
    {0,5},{1,4},{2,3},{3,2},{4,1},{5,0},
    {6,0},{5,1},{4,2},{3,3},{2,4},{1,5},{0,6},
    {0,7},{1,6},{2,5},{3,4},{4,3},{5,2},{6,1},{7,0},
    {7,1},{6,2},{5,3},{4,4},{3,5},{2,6},{1,7},
    {2,7},{3,6},{4,5},{5,4},{6,3},{7,2},
    {7,3},{6,4},{5,5},{4,6},{3,7},
    {4,7},{5,6},{6,5},{7,4},
    {7,5},{6,6},{5,7},
    {6,7},{7,6},
    {7,7}
}};

void writeU32(std::ostream& out, std::uint32_t value) {
    std::uint8_t b[4] = {
        static_cast<std::uint8_t>(value & 0xFFu),
        static_cast<std::uint8_t>((value >> 8) & 0xFFu),
        static_cast<std::uint8_t>((value >> 16) & 0xFFu),
        static_cast<std::uint8_t>((value >> 24) & 0xFFu)
    };
    out.write(reinterpret_cast<const char*>(b), 4);
}

std::uint32_t readU32(std::istream& in) {
    std::uint8_t b[4]{};
    in.read(reinterpret_cast<char*>(b), 4);
    if (!in) {
        throw std::runtime_error("Unexpected end of JLC header.");
    }

    return static_cast<std::uint32_t>(b[0])
        | (static_cast<std::uint32_t>(b[1]) << 8)
        | (static_cast<std::uint32_t>(b[2]) << 16)
        | (static_cast<std::uint32_t>(b[3]) << 24);
}

std::uint32_t signedToUnsigned(int value) {
    const std::int32_t v = static_cast<std::int32_t>(value);
    return (static_cast<std::uint32_t>(v) << 1)
         ^ static_cast<std::uint32_t>(v >> 31);
}

int unsignedToSigned(std::uint32_t value) {
    return static_cast<int>(
        (value >> 1) ^ static_cast<std::uint32_t>(
            -static_cast<std::int32_t>(value & 1u)
        )
    );
}

void writeVarUInt(std::vector<std::uint8_t>& out, std::uint32_t value) {
    while (value >= 0x80u) {
        out.push_back(static_cast<std::uint8_t>((value & 0x7Fu) | 0x80u));
        value >>= 7;
    }
    out.push_back(static_cast<std::uint8_t>(value));
}

std::uint32_t readVarUInt(
    const std::vector<std::uint8_t>& data,
    std::size_t& pos
) {
    std::uint32_t result = 0;
    int shift = 0;

    for (int i = 0; i < 5; ++i) {
        if (pos >= data.size()) {
            throw std::runtime_error("Unexpected end of compressed data.");
        }

        const std::uint8_t byte = data[pos++];
        result |= static_cast<std::uint32_t>(byte & 0x7Fu) << shift;

        if ((byte & 0x80u) == 0) {
            return result;
        }

        shift += 7;
    }

    throw std::runtime_error("Invalid variable-length integer.");
}

std::array<int, 64> toZigZag(const QuantizedBlock& block) {
    std::array<int, 64> result{};

    for (std::size_t i = 0; i < ZIGZAG.size(); ++i) {
        const auto [row, col] = ZIGZAG[i];
        result[i] = block[row][col];
    }

    return result;
}

QuantizedBlock fromZigZag(const std::array<int, 64>& data) {
    QuantizedBlock result{};

    for (std::size_t i = 0; i < ZIGZAG.size(); ++i) {
        const auto [row, col] = ZIGZAG[i];
        result[row][col] = data[i];
    }

    return result;
}

void encodeBlockRLE(
    const std::array<int, 64>& values,
    std::vector<std::uint8_t>& out
) {
    std::size_t i = 0;

    while (i < values.size()) {
        std::uint8_t zeros = 0;

        while (
            i < values.size()
            && values[i] == 0
            && zeros < 64
        ) {
            ++zeros;
            ++i;
        }

        out.push_back(zeros);

        if (i == values.size()) {
            // value == 0 marks the end of this block after trailing zeros.
            writeVarUInt(out, 0);
            return;
        }

        // Non-zero coefficient follows the zero run.
        writeVarUInt(out, signedToUnsigned(values[i]));
        ++i;
    }
}

std::array<int, 64> decodeBlockRLE(
    const std::vector<std::uint8_t>& data,
    std::size_t& pos
) {
    std::array<int, 64> values{};
    std::size_t index = 0;

    while (index < values.size()) {
        if (pos >= data.size()) {
            throw std::runtime_error("Unexpected end while decoding RLE.");
        }

        const std::uint8_t zeros = data[pos++];

        if (index + zeros > values.size()) {
            throw std::runtime_error("Invalid RLE zero run.");
        }

        index += zeros;

        const std::uint32_t encodedValue = readVarUInt(data, pos);

        if (encodedValue == 0) {
            if (index != values.size()) {
                throw std::runtime_error("Premature end-of-block marker.");
            }
            break;
        }

        if (index >= values.size()) {
            throw std::runtime_error("RLE coefficient exceeds block.");
        }

        values[index++] = unsignedToSigned(encodedValue);
    }

    return values;
}

} // namespace

EncodedData encodeImage(const Image& image, int quality) {
    if (image.width <= 0 || image.height <= 0) {
        throw std::runtime_error("Image is empty.");
    }

    EncodedData encoded;
    encoded.width = image.width;
    encoded.height = image.height;
    encoded.quality = quality;
    encoded.stats.originalBytes = image.pixels.size();

    const auto q = makeQuantizationMatrix(quality);

    const int blocksX = (image.width + BLOCK_SIZE - 1) / BLOCK_SIZE;
    const int blocksY = (image.height + BLOCK_SIZE - 1) / BLOCK_SIZE;

    for (int by = 0; by < blocksY; ++by) {
        for (int bx = 0; bx < blocksX; ++bx) {
            Block block{};

            for (int y = 0; y < BLOCK_SIZE; ++y) {
                for (int x = 0; x < BLOCK_SIZE; ++x) {
                    const int srcX = std::min(
                        bx * BLOCK_SIZE + x,
                        image.width - 1
                    );
                    const int srcY = std::min(
                        by * BLOCK_SIZE + y,
                        image.height - 1
                    );

                    block[y][x] =
                        static_cast<double>(image.at(srcX, srcY)) - 128.0;
                }
            }

            const Block transformed = dct2D(block);
            const QuantizedBlock quantized = quantize(transformed, q);
            const auto zz = toZigZag(quantized);

            for (const int value : zz) {
                ++encoded.stats.totalCoefficients;
                if (value == 0) {
                    ++encoded.stats.zeroCoefficients;
                }
            }

            encodeBlockRLE(zz, encoded.payload);
        }
    }

    // 4 magic + 4 width + 4 height + 4 quality + 4 payload size
    encoded.stats.compressedBytes = 20 + encoded.payload.size();
    return encoded;
}

Image decodeImage(const EncodedData& encoded) {
    if (encoded.width <= 0 || encoded.height <= 0) {
        throw std::runtime_error("Invalid encoded dimensions.");
    }

    Image image;
    image.width = encoded.width;
    image.height = encoded.height;
    image.pixels.resize(
        static_cast<std::size_t>(image.width) * image.height
    );

    const auto q = makeQuantizationMatrix(encoded.quality);

    const int blocksX = (image.width + BLOCK_SIZE - 1) / BLOCK_SIZE;
    const int blocksY = (image.height + BLOCK_SIZE - 1) / BLOCK_SIZE;

    std::size_t pos = 0;

    for (int by = 0; by < blocksY; ++by) {
        for (int bx = 0; bx < blocksX; ++bx) {
            const auto zz = decodeBlockRLE(encoded.payload, pos);
            const QuantizedBlock quantized = fromZigZag(zz);
            const Block dequantized = dequantize(quantized, q);
            const Block restored = idct2D(dequantized);

            for (int y = 0; y < BLOCK_SIZE; ++y) {
                for (int x = 0; x < BLOCK_SIZE; ++x) {
                    const int dstX = bx * BLOCK_SIZE + x;
                    const int dstY = by * BLOCK_SIZE + y;

                    if (dstX >= image.width || dstY >= image.height) {
                        continue;
                    }

                    const double shifted = restored[y][x] + 128.0;
                    const double clipped = std::clamp(shifted, 0.0, 255.0);

                    image.at(dstX, dstY) = static_cast<std::uint8_t>(
                        std::lround(clipped)
                    );
                }
            }
        }
    }

    if (pos != encoded.payload.size()) {
        throw std::runtime_error("JLC payload contains unused trailing bytes.");
    }

    return image;
}

void saveJLC(const EncodedData& encoded, const std::string& filename) {
    std::ofstream out(filename, std::ios::binary);

    if (!out) {
        throw std::runtime_error("Cannot create compressed file: " + filename);
    }

    out.write(MAGIC, 4);
    writeU32(out, static_cast<std::uint32_t>(encoded.width));
    writeU32(out, static_cast<std::uint32_t>(encoded.height));
    writeU32(out, static_cast<std::uint32_t>(encoded.quality));
    writeU32(out, static_cast<std::uint32_t>(encoded.payload.size()));

    out.write(
        reinterpret_cast<const char*>(encoded.payload.data()),
        static_cast<std::streamsize>(encoded.payload.size())
    );

    if (!out) {
        throw std::runtime_error("Failed while writing compressed JLC file.");
    }
}

EncodedData loadJLC(const std::string& filename) {
    std::ifstream in(filename, std::ios::binary);

    if (!in) {
        throw std::runtime_error("Cannot open compressed file: " + filename);
    }

    char magic[4]{};
    in.read(magic, 4);

    if (!in || std::memcmp(magic, MAGIC, 4) != 0) {
        throw std::runtime_error("Not a valid JLC1 file.");
    }

    EncodedData encoded;
    encoded.width = static_cast<int>(readU32(in));
    encoded.height = static_cast<int>(readU32(in));
    encoded.quality = static_cast<int>(readU32(in));
    const std::uint32_t payloadSize = readU32(in);

    if (encoded.width <= 0 || encoded.height <= 0) {
        throw std::runtime_error("Invalid image dimensions in JLC header.");
    }

    if (encoded.quality < 1 || encoded.quality > 100) {
        throw std::runtime_error("Invalid quality value in JLC header.");
    }

    encoded.payload.resize(payloadSize);
    in.read(
        reinterpret_cast<char*>(encoded.payload.data()),
        static_cast<std::streamsize>(payloadSize)
    );

    if (in.gcount() != static_cast<std::streamsize>(payloadSize)) {
        throw std::runtime_error("Unexpected end of JLC payload.");
    }

    encoded.stats.originalBytes =
        static_cast<std::size_t>(encoded.width) * encoded.height;
    encoded.stats.compressedBytes = 20 + encoded.payload.size();

    return encoded;
}
