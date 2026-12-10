#ifndef NOVA_RASTER_H
#define NOVA_RASTER_H
#include <stdint.h>
typedef struct {
 volatile uint8_t *pixels;
 int32_t width, height, stride;
} nova_surface;
void nova_rectangle(nova_surface s, int32_t x, int32_t y,
                    int32_t width, int32_t height, uint8_t color);
#endif
