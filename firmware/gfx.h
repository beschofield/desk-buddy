// Small smooth-edged shape drawing, straight into an RGB565 picture.
// The calls mirror the browser canvas used by the character designs in index.html.
#pragma once
#include <cstdint>

namespace gfx {
void target(uint16_t* pixels, int w, int h);
void clear(uint32_t rgb);

void save();
void restore();
void translate(float x, float y);
void rotate(float radians);
void scale(float x, float y);
void alpha(float a);  // 0 to 1; not part of save and restore

void begin();
void move(float x, float y);
void line(float x, float y);
void quad(float cx, float cy, float x, float y);
void cubic(float ax, float ay, float bx, float by, float x, float y);
void fill(uint32_t rgb);
void stroke(uint32_t rgb, float width);  // round ends and corners

void ellipse(float x, float y, float rx, float ry, uint32_t rgb, float angle = 0);
uint32_t mix(uint32_t a, uint32_t b, float k);
}
