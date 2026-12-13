#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace holo {

struct Image {
    int width = 0, height = 0;
    std::vector<uint32_t> pixels;  // 0xAARRGGBB
    bool ok() const { return width > 0 && height > 0 && !pixels.empty(); }
};

// Loads PNG/JPEG/etc. via stb_image. Returns false on failure.
bool loadImage(const std::string& path, Image& out);
// Generates a small solid-color placeholder image (used for missing gallery art).
Image makePlaceholderImage(int w, int h, uint32_t color);

}  // namespace holo
