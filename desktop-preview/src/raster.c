#include "raster.h"

void nova_rectangle(nova_surface s, int32_t x, int32_t y,
                    int32_t width, int32_t height, uint8_t color)
{
    if (!s.pixels || s.width <= 0 || s.height <= 0 ||
        s.width > 4096 || s.height > 4096 ||
        s.stride < s.width || s.stride > 16384 ||
        width <= 0 || height <= 0)
        return;
    const int64_t right = (int64_t)x + width;
    const int64_t bottom = (int64_t)y + height;
    const int32_t left = x < 0 ? 0 : x;
    const int32_t top = y < 0 ? 0 : y;
    const int32_t end_x = right > s.width ? s.width : (int32_t)right;
    const int32_t end_y = bottom > s.height ? s.height : (int32_t)bottom;
    for (int32_t row = top; row < end_y; ++row)
        for (int32_t col = left; col < end_x; ++col)
            s.pixels[row * s.stride + col] = color;
}
