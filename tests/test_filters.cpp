#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <numeric>

#include "imgtool/filters.hpp"
#include "imgtool/io.hpp"

namespace {
int failures = 0;
void expect(bool condition, const char* message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; ++failures; }
}
}

int main() {
    imgtool::Image rgb(2, 1, 3);
    rgb.at(0, 0, 0) = 255;
    rgb.at(1, 0, 1) = 255;
    const auto gray = imgtool::grayscale(rgb);
    expect(gray.channels() == 1, "grayscale produces one channel");
    expect(gray.at(1, 0) > gray.at(0, 0), "luminance gives green more weight than red");

    imgtool::Image step(5, 5, 1);
    for (std::size_t y = 0; y < 5; ++y) for (std::size_t x = 3; x < 5; ++x) step.at(x, y) = 255;
    const auto edges = imgtool::sobel_edges(step, 1);
    expect(edges.at(2, 2) > 0, "Sobel detects a vertical edge");
    expect(edges.at(0, 2) == 0, "Sobel leaves a flat region dark");

    const auto binary = imgtool::threshold(step, 128);
    expect(binary.at(0, 0) == 0 && binary.at(4, 4) == 255, "threshold separates dark and light pixels");

    const auto resized = imgtool::resize_bilinear(step, 10, 8, 2);
    expect(resized.width() == 10 && resized.height() == 8, "resize returns requested dimensions");

    const auto blurred = imgtool::gaussian_blur(step, 1, 1.0, 2);
    expect(blurred.at(2, 2) > 0 && blurred.at(2, 2) < 255, "Gaussian blur smooths an edge");

    const auto bins = imgtool::histogram(step);
    expect(std::accumulate(bins.begin(), bins.end(), std::size_t{0}) == step.width() * step.height(), "histogram counts every pixel");

    const auto path = std::filesystem::temp_directory_path() / "imgtool_roundtrip.pgm";
    imgtool::write_netpbm(step, path);
    const auto loaded = imgtool::read_netpbm(path);
    expect(loaded.data() == step.data(), "Netpbm I/O round-trips pixel data");
    std::filesystem::remove(path);

    if (failures == 0) std::cout << "All filter tests passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
