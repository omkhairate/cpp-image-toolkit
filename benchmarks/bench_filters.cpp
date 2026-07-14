#include <chrono>
#include <iomanip>
#include <iostream>
#include <string_view>

#include "imgtool/filters.hpp"

template <typename Function>
void benchmark(std::string_view name, int iterations, Function function) {
    const auto start = std::chrono::steady_clock::now();
    for (int iteration = 0; iteration < iterations; ++iteration) function();
    const auto elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    std::cout << std::left << std::setw(24) << name << std::right << std::fixed << std::setprecision(2) << elapsed / iterations << " ms/op\n";
}

int main() {
    imgtool::Image image(1920, 1080, 3);
    for (std::size_t i = 0; i < image.size(); ++i) image.data()[i] = static_cast<std::uint8_t>((i * 31U) % 256U);
    std::cout << "imgtool benchmark — 1920x1080 RGB\n";
    benchmark("grayscale", 10, [&] { auto output = imgtool::grayscale(image); (void)output; });
    benchmark("gaussian blur r=3", 5, [&] { auto output = imgtool::gaussian_blur(image, 3, 1.4); (void)output; });
    benchmark("sobel", 5, [&] { auto output = imgtool::sobel_edges(image); (void)output; });
    benchmark("resize to 1280x720", 5, [&] { auto output = imgtool::resize_bilinear(image, 1280, 720); (void)output; });
}
