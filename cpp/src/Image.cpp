#include "Image.hpp"

#include <cctype>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>

std::uint8_t& Image::at(int x, int y) {
    return pixels[static_cast<std::size_t>(y) * width + x];
}

std::uint8_t Image::at(int x, int y) const {
    return pixels[static_cast<std::size_t>(y) * width + x];
}

static std::string readToken(std::ifstream& file) {
    std::string token;
    char ch = 0;

    while (file.get(ch)) {
        if (std::isspace(static_cast<unsigned char>(ch))) {
            continue;
        }

        if (ch == '#') {
            file.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        token += ch;
        break;
    }

    while (file.get(ch)) {
        if (std::isspace(static_cast<unsigned char>(ch))) {
            break;
        }
        token += ch;
    }

    return token;
}

Image loadPGM(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);

    if (!file) {
        throw std::runtime_error("Cannot open input image: " + filename);
    }

    const std::string magic = readToken(file);
    if (magic != "P5") {
        throw std::runtime_error("Only binary PGM (P5) is supported.");
    }

    Image image;
    image.width = std::stoi(readToken(file));
    image.height = std::stoi(readToken(file));
    const int maxValue = std::stoi(readToken(file));

    if (image.width <= 0 || image.height <= 0) {
        throw std::runtime_error("Invalid PGM dimensions.");
    }

    if (maxValue != 255) {
        throw std::runtime_error("Only 8-bit PGM images with maxValue=255 are supported.");
    }

    image.pixels.resize(static_cast<std::size_t>(image.width) * image.height);

    file.read(
        reinterpret_cast<char*>(image.pixels.data()),
        static_cast<std::streamsize>(image.pixels.size())
    );

    if (file.gcount() != static_cast<std::streamsize>(image.pixels.size())) {
        throw std::runtime_error("Unexpected end of PGM pixel data.");
    }

    return image;
}

void savePGM(const Image& image, const std::string& filename) {
    std::ofstream file(filename, std::ios::binary);

    if (!file) {
        throw std::runtime_error("Cannot create output image: " + filename);
    }

    file << "P5\n"
         << image.width << ' ' << image.height << "\n"
         << "255\n";

    file.write(
        reinterpret_cast<const char*>(image.pixels.data()),
        static_cast<std::streamsize>(image.pixels.size())
    );

    if (!file) {
        throw std::runtime_error("Failed while writing PGM image.");
    }
}
