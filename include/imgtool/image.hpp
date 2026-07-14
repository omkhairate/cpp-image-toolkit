#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace imgtool {

class Image {
public:
    Image() = default;
    Image(std::size_t width, std::size_t height, std::size_t channels, std::uint8_t value = 0)
        : width_(width), height_(height), channels_(channels), pixels_(width * height * channels, value) {
        if (width == 0 || height == 0 || (channels != 1 && channels != 3)) {
            throw std::invalid_argument("Image dimensions must be positive and channels must be 1 or 3");
        }
    }

    [[nodiscard]] std::size_t width() const noexcept { return width_; }
    [[nodiscard]] std::size_t height() const noexcept { return height_; }
    [[nodiscard]] std::size_t channels() const noexcept { return channels_; }
    [[nodiscard]] std::size_t size() const noexcept { return pixels_.size(); }

    std::uint8_t& at(std::size_t x, std::size_t y, std::size_t channel = 0) {
        return pixels_.at(index(x, y, channel));
    }
    const std::uint8_t& at(std::size_t x, std::size_t y, std::size_t channel = 0) const {
        return pixels_.at(index(x, y, channel));
    }
    [[nodiscard]] std::vector<std::uint8_t>& data() noexcept { return pixels_; }
    [[nodiscard]] const std::vector<std::uint8_t>& data() const noexcept { return pixels_; }

private:
    [[nodiscard]] std::size_t index(std::size_t x, std::size_t y, std::size_t channel) const {
        if (x >= width_ || y >= height_ || channel >= channels_) {
            throw std::out_of_range("Pixel coordinate outside image");
        }
        return (y * width_ + x) * channels_ + channel;
    }

    std::size_t width_{0};
    std::size_t height_{0};
    std::size_t channels_{0};
    std::vector<std::uint8_t> pixels_;
};

}  // namespace imgtool
