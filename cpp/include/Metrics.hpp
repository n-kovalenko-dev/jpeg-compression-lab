#pragma once

#include "Image.hpp"

double calculateMSE(const Image& original, const Image& restored);
double calculatePSNR(const Image& original, const Image& restored);
