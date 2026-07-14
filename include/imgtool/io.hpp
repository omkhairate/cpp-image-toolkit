#pragma once

#include <filesystem>

#include "imgtool/image.hpp"

namespace imgtool {

Image read_netpbm(const std::filesystem::path& path);
void write_netpbm(const Image& image, const std::filesystem::path& path);

}  // namespace imgtool
