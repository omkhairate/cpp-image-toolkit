#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "imgtool/image.hpp"

namespace imgtool {

Image grayscale(const Image& source);
Image gaussian_blur(const Image& source, std::size_t radius, double sigma, std::size_t threads = 0);
Image sobel_edges(const Image& source, std::size_t threads = 0);
Image threshold(const Image& source, std::uint8_t cutoff);
Image resize_bilinear(const Image& source, std::size_t width, std::size_t height, std::size_t threads = 0);
std::array<std::size_t, 256> histogram(const Image& source);

}  // namespace imgtool
