#include "imgtool/io.hpp"

#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>

namespace imgtool {
namespace {

std::string next_token(std::istream& input) {
    std::string token;
    while (input >> token) {
        if (!token.empty() && token.front() == '#') {
            input.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }
        return token;
    }
    throw std::runtime_error("Unexpected end of Netpbm header");
}

}  // namespace

Image read_netpbm(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot open input image: " + path.string());
    const auto magic = next_token(input);
    const auto channels = magic == "P5" ? 1U : magic == "P6" ? 3U : 0U;
    if (channels == 0) throw std::runtime_error("Only binary PGM (P5) and PPM (P6) files are supported");
    const auto width = static_cast<std::size_t>(std::stoull(next_token(input)));
    const auto height = static_cast<std::size_t>(std::stoull(next_token(input)));
    if (next_token(input) != "255") throw std::runtime_error("Only 8-bit Netpbm images are supported");
    input.get();
    Image image(width, height, channels);
    input.read(reinterpret_cast<char*>(image.data().data()), static_cast<std::streamsize>(image.size()));
    if (input.gcount() != static_cast<std::streamsize>(image.size())) throw std::runtime_error("Image pixel data is truncated");
    return image;
}

void write_netpbm(const Image& image, const std::filesystem::path& path) {
    std::ofstream output(path, std::ios::binary);
    if (!output) throw std::runtime_error("Cannot open output image: " + path.string());
    output << (image.channels() == 1 ? "P5\n" : "P6\n") << image.width() << ' ' << image.height() << "\n255\n";
    output.write(reinterpret_cast<const char*>(image.data().data()), static_cast<std::streamsize>(image.size()));
    if (!output) throw std::runtime_error("Failed while writing output image");
}

}  // namespace imgtool
