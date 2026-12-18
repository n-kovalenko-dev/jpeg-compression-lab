#include "Codec.hpp"
#include "Image.hpp"
#include "Metrics.hpp"

#include <filesystem>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

void printUsage(const char* program) {
    std::cout
        << "JPEG-like educational codec\n\n"
        << "Commands:\n"
        << "  " << program
        << " encode <input.pgm> <output.jlc> <quality 1..100>\n"
        << "  " << program
        << " decode <input.jlc> <output.pgm>\n"
        << "  " << program
        << " test <input.pgm> <output.jlc> <restored.pgm> <quality 1..100>\n\n"
        << "Example:\n"
        << "  " << program << " test samples/gray.pgm compressed.jlc restored.pgm 50\n";
}

int main(int argc, char* argv[]) {
    try {
        if (argc < 2) {
            printUsage(argv[0]);
            return 0;
        }

        const std::string command = argv[1];

        if (command == "encode") {
            if (argc != 5) {
                printUsage(argv[0]);
                return 1;
            }

            const std::string inputFile = argv[2];
            const std::string outputFile = argv[3];
            const int quality = std::stoi(argv[4]);

            const Image image = loadPGM(inputFile);
            EncodedData encoded = encodeImage(image, quality);
            saveJLC(encoded, outputFile);

            const double ratio =
                encoded.stats.compressedBytes == 0
                ? 0.0
                : static_cast<double>(encoded.stats.originalBytes)
                    / encoded.stats.compressedBytes;

            const double zeroPercent =
                encoded.stats.totalCoefficients == 0
                ? 0.0
                : 100.0 * encoded.stats.zeroCoefficients
                    / encoded.stats.totalCoefficients;

            std::cout << std::fixed << std::setprecision(3)
                      << "Encoded successfully.\n"
                      << "Original raw bytes: "
                      << encoded.stats.originalBytes << '\n'
                      << "Compressed bytes: "
                      << encoded.stats.compressedBytes << '\n'
                      << "Compression ratio: "
                      << ratio << ":1\n"
                      << "Zero coefficients: "
                      << zeroPercent << "%\n";

            return 0;
        }

        if (command == "decode") {
            if (argc != 4) {
                printUsage(argv[0]);
                return 1;
            }

            const EncodedData encoded = loadJLC(argv[2]);
            const Image image = decodeImage(encoded);
            savePGM(image, argv[3]);

            std::cout << "Decoded successfully.\n";
            return 0;
        }

        if (command == "test") {
            if (argc != 6) {
                printUsage(argv[0]);
                return 1;
            }

            const std::string inputFile = argv[2];
            const std::string compressedFile = argv[3];
            const std::string restoredFile = argv[4];
            const int quality = std::stoi(argv[5]);

            const Image original = loadPGM(inputFile);

            EncodedData encoded = encodeImage(original, quality);
            saveJLC(encoded, compressedFile);

            // Decode exactly what was written to disk.
            const EncodedData fromFile = loadJLC(compressedFile);
            const Image restored = decodeImage(fromFile);
            savePGM(restored, restoredFile);

            const double mse = calculateMSE(original, restored);
            const double psnr = calculatePSNR(original, restored);

            const std::uintmax_t compressedBytes =
                fs::file_size(compressedFile);

            const double ratio =
                compressedBytes == 0
                ? 0.0
                : static_cast<double>(original.pixels.size())
                    / static_cast<double>(compressedBytes);

            const double zeroPercent =
                encoded.stats.totalCoefficients == 0
                ? 0.0
                : 100.0 * encoded.stats.zeroCoefficients
                    / encoded.stats.totalCoefficients;

            std::cout << std::fixed << std::setprecision(4)
                      << "Quality: " << quality << "\n"
                      << "MSE: " << mse << "\n"
                      << "PSNR: " << psnr << " dB\n"
                      << "Raw image bytes: "
                      << original.pixels.size() << "\n"
                      << "Compressed file bytes: "
                      << compressedBytes << "\n"
                      << "Compression ratio: "
                      << ratio << ":1\n"
                      << "Zero DCT coefficients: "
                      << zeroPercent << "%\n";

            return 0;
        }

        printUsage(argv[0]);
        return 1;
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
