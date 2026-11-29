#ifndef IMAGE_H
#define IMAGE_H

#include <string>
#include <vector>
#include <cstdint>

struct BmpInfo {
    int width;
    int height;
    int bitsPerPixel;
};

struct Image {
    int width;
    int height;
    std::vector<uint8_t> pixels;
};

#endif