#include "holo/image.h"

#include <cstdio>
#include <fstream>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

namespace holo {

bool loadImage(const std::string& path, Image& out) {
    int w = 0, h = 0, comp = 0;
    stbi_uc* data = stbi_load(path.c_str(), &w, &h, &comp, 4);
    if (!data) return false;
    out.width = w;
    out.height = h;
    out.pixels.resize((size_t)w * h);
    for (int i = 0; i < w * h; i++) {
        uint8_t r = data[i * 4 + 0], g = data[i * 4 + 1], b = data[i * 4 + 2], a = data[i * 4 + 3];
        out.pixels[i] = ((uint32_t)a << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
    }
    stbi_image_free(data);
    return true;
}

Image makePlaceholderImage(int w, int h, uint32_t color) {
    Image im;
    im.width = w;
    im.height = h;
    im.pixels.assign((size_t)w * h, color);
    return im;
}

}  // namespace holo
