#include "Metrics.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

double calculateMSE(const Image& original, const Image& restored) {
    if (
        original.width != restored.width ||
        original.height != restored.height
    ) {
        throw std::runtime_error("Images must have equal dimensions.");
    }

    if (original.pixels.empty()) {
        return 0.0;
    }

    double sum = 0.0;

    for (std::size_t i = 0; i < original.pixels.size(); ++i) {
        const double diff =
            static_cast<double>(original.pixels[i]) -
            static_cast<double>(restored.pixels[i]);

        sum += diff * diff;
    }

    return sum / static_cast<double>(original.pixels.size());
}

double calculatePSNR(const Image& original, const Image& restored) {
    const double mse = calculateMSE(original, restored);

    if (mse == 0.0) {
        return std::numeric_limits<double>::infinity();
    }

    return 10.0 * std::log10((255.0 * 255.0) / mse);
}
