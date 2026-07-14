#include "imgtool/filters.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <thread>
#include <vector>

namespace imgtool {
namespace {

std::uint8_t clamp_byte(double value) {
    return static_cast<std::uint8_t>(std::clamp(std::lround(value), 0L, 255L));
}

template <typename Function>
void parallel_rows(std::size_t rows, std::size_t requested_threads, Function function) {
    std::size_t thread_count = requested_threads == 0 ? std::thread::hardware_concurrency() : requested_threads;
    thread_count = std::clamp<std::size_t>(thread_count, 1, rows);
    if (thread_count == 1 || rows < 32) {
        function(0, rows);
        return;
    }
    std::vector<std::thread> workers;
    workers.reserve(thread_count);
    const auto rows_per_thread = (rows + thread_count - 1) / thread_count;
    for (std::size_t worker = 0; worker < thread_count; ++worker) {
        const auto begin = worker * rows_per_thread;
        const auto end = std::min(rows, begin + rows_per_thread);
        if (begin < end) workers.emplace_back(function, begin, end);
    }
    for (auto& worker : workers) worker.join();
}

std::vector<double> gaussian_kernel(std::size_t radius, double sigma) {
    if (radius == 0 || sigma <= 0.0) throw std::invalid_argument("Blur radius and sigma must be positive");
    std::vector<double> kernel(radius * 2 + 1);
    double sum = 0.0;
    for (std::size_t i = 0; i < kernel.size(); ++i) {
        const auto distance = static_cast<double>(static_cast<long>(i) - static_cast<long>(radius));
        kernel[i] = std::exp(-(distance * distance) / (2.0 * sigma * sigma));
        sum += kernel[i];
    }
    for (auto& value : kernel) value /= sum;
    return kernel;
}

}  // namespace

Image grayscale(const Image& source) {
    if (source.channels() == 1) return source;
    Image result(source.width(), source.height(), 1);
    for (std::size_t y = 0; y < source.height(); ++y) {
        for (std::size_t x = 0; x < source.width(); ++x) {
            result.at(x, y) = clamp_byte(0.2126 * source.at(x, y, 0) + 0.7152 * source.at(x, y, 1) + 0.0722 * source.at(x, y, 2));
        }
    }
    return result;
}

Image gaussian_blur(const Image& source, std::size_t radius, double sigma, std::size_t threads) {
    const auto kernel = gaussian_kernel(radius, sigma);
    Image horizontal(source.width(), source.height(), source.channels());
    Image result(source.width(), source.height(), source.channels());
    parallel_rows(source.height(), threads, [&](std::size_t begin, std::size_t end) {
        for (std::size_t y = begin; y < end; ++y) for (std::size_t x = 0; x < source.width(); ++x) for (std::size_t c = 0; c < source.channels(); ++c) {
            double sum = 0.0;
            for (std::size_t k = 0; k < kernel.size(); ++k) {
                const auto offset = static_cast<long>(k) - static_cast<long>(radius);
                const auto sample_x = static_cast<std::size_t>(std::clamp<long>(static_cast<long>(x) + offset, 0, static_cast<long>(source.width() - 1)));
                sum += kernel[k] * source.at(sample_x, y, c);
            }
            horizontal.at(x, y, c) = clamp_byte(sum);
        }
    });
    parallel_rows(source.height(), threads, [&](std::size_t begin, std::size_t end) {
        for (std::size_t y = begin; y < end; ++y) for (std::size_t x = 0; x < source.width(); ++x) for (std::size_t c = 0; c < source.channels(); ++c) {
            double sum = 0.0;
            for (std::size_t k = 0; k < kernel.size(); ++k) {
                const auto offset = static_cast<long>(k) - static_cast<long>(radius);
                const auto sample_y = static_cast<std::size_t>(std::clamp<long>(static_cast<long>(y) + offset, 0, static_cast<long>(source.height() - 1)));
                sum += kernel[k] * horizontal.at(x, sample_y, c);
            }
            result.at(x, y, c) = clamp_byte(sum);
        }
    });
    return result;
}

Image sobel_edges(const Image& source, std::size_t threads) {
    const auto gray = grayscale(source);
    Image result(gray.width(), gray.height(), 1);
    constexpr int gx[3][3] = {{-1, 0, 1}, {-2, 0, 2}, {-1, 0, 1}};
    constexpr int gy[3][3] = {{-1, -2, -1}, {0, 0, 0}, {1, 2, 1}};
    parallel_rows(gray.height(), threads, [&](std::size_t begin, std::size_t end) {
        for (std::size_t y = begin; y < end; ++y) for (std::size_t x = 0; x < gray.width(); ++x) {
            int sum_x = 0, sum_y = 0;
            for (int ky = -1; ky <= 1; ++ky) for (int kx = -1; kx <= 1; ++kx) {
                const auto sx = static_cast<std::size_t>(std::clamp<long>(static_cast<long>(x) + kx, 0, static_cast<long>(gray.width() - 1)));
                const auto sy = static_cast<std::size_t>(std::clamp<long>(static_cast<long>(y) + ky, 0, static_cast<long>(gray.height() - 1)));
                const auto pixel = gray.at(sx, sy);
                sum_x += gx[ky + 1][kx + 1] * pixel;
                sum_y += gy[ky + 1][kx + 1] * pixel;
            }
            result.at(x, y) = clamp_byte(std::hypot(sum_x, sum_y));
        }
    });
    return result;
}

Image threshold(const Image& source, std::uint8_t cutoff) {
    auto result = grayscale(source);
    for (auto& pixel : result.data()) pixel = pixel >= cutoff ? 255 : 0;
    return result;
}

Image resize_bilinear(const Image& source, std::size_t width, std::size_t height, std::size_t threads) {
    Image result(width, height, source.channels());
    const double scale_x = static_cast<double>(source.width()) / static_cast<double>(width);
    const double scale_y = static_cast<double>(source.height()) / static_cast<double>(height);
    parallel_rows(height, threads, [&](std::size_t begin, std::size_t end) {
        for (std::size_t y = begin; y < end; ++y) for (std::size_t x = 0; x < width; ++x) {
            const double source_x = std::max(0.0, (static_cast<double>(x) + 0.5) * scale_x - 0.5);
            const double source_y = std::max(0.0, (static_cast<double>(y) + 0.5) * scale_y - 0.5);
            const auto x0 = static_cast<std::size_t>(source_x), y0 = static_cast<std::size_t>(source_y);
            const auto x1 = std::min(x0 + 1, source.width() - 1), y1 = std::min(y0 + 1, source.height() - 1);
            const double dx = source_x - static_cast<double>(x0), dy = source_y - static_cast<double>(y0);
            for (std::size_t c = 0; c < source.channels(); ++c) {
                const double top = source.at(x0, y0, c) * (1.0 - dx) + source.at(x1, y0, c) * dx;
                const double bottom = source.at(x0, y1, c) * (1.0 - dx) + source.at(x1, y1, c) * dx;
                result.at(x, y, c) = clamp_byte(top * (1.0 - dy) + bottom * dy);
            }
        }
    });
    return result;
}

std::array<std::size_t, 256> histogram(const Image& source) {
    const auto gray = grayscale(source);
    std::array<std::size_t, 256> bins{};
    for (const auto pixel : gray.data()) ++bins[pixel];
    return bins;
}

}  // namespace imgtool
