#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

#include "imgtool/filters.hpp"
#include "imgtool/io.hpp"

namespace {
void usage() {
    std::cout << "Usage: imgtool INPUT --output OUTPUT [operations]\n\n"
                 "Operations are applied from left to right:\n"
                 "  --grayscale\n  --blur RADIUS SIGMA\n  --sobel\n"
                 "  --threshold VALUE\n  --resize WIDTH HEIGHT\n  --histogram\n"
                 "  --threads COUNT\n";
}
}

int main(int argc, char** argv) {
    if (argc < 2) { usage(); return 1; }
    try {
        imgtool::Image image = imgtool::read_netpbm(argv[1]);
        std::filesystem::path output_path;
        std::size_t threads = 0;
        const auto start = std::chrono::steady_clock::now();
        for (int i = 2; i < argc; ++i) {
            const std::string option = argv[i];
            if (option == "--output" && i + 1 < argc) output_path = argv[++i];
            else if (option == "--threads" && i + 1 < argc) threads = std::stoull(argv[++i]);
            else if (option == "--grayscale") image = imgtool::grayscale(image);
            else if (option == "--blur" && i + 2 < argc) {
                const auto radius = std::stoull(argv[++i]);
                const auto sigma = std::stod(argv[++i]);
                image = imgtool::gaussian_blur(image, radius, sigma, threads);
            }
            else if (option == "--sobel") image = imgtool::sobel_edges(image, threads);
            else if (option == "--threshold" && i + 1 < argc) image = imgtool::threshold(image, static_cast<std::uint8_t>(std::stoul(argv[++i])));
            else if (option == "--resize" && i + 2 < argc) {
                const auto width = std::stoull(argv[++i]);
                const auto height = std::stoull(argv[++i]);
                image = imgtool::resize_bilinear(image, width, height, threads);
            }
            else if (option == "--histogram") {
                const auto bins = imgtool::histogram(image);
                for (std::size_t value = 0; value < bins.size(); ++value) if (bins[value] != 0) std::cout << value << ',' << bins[value] << '\n';
            } else throw std::invalid_argument("Unknown or incomplete option: " + option);
        }
        if (!output_path.empty()) imgtool::write_netpbm(image, output_path);
        const auto elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        std::cerr << "Processed " << image.width() << 'x' << image.height() << " image in " << elapsed << " ms\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "imgtool: " << error.what() << '\n';
        return 2;
    }
}
