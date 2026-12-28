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
void close();
void fill(uint32_t rgb);
void stroke(uint32_t rgb, float width, bool flat = false);  // round corners, and round ends unless flat

// A path written the way SVG does it: "MCQZ" with the numbers listed after it.
// Knows M L Q T C Z, and the lowercase versions measured from the current point.
void path(const char* steps, const float* numbers);

// Keep drawing inside a circle until unclip.
void clip(float x, float y, float radius);
void unclip();
// Keep drawing inside a rectangle until noWindow. Only for an origin that hasn't been turned or scaled.
void window(float x, float y, float w, float h);
void noWindow();

// Text in the letters from font.h. The y is the middle of the line. Not turned or scaled with the origin.
enum Align { LEFT, CENTER, RIGHT };
void text(float x, float y, const char* words, float size, uint32_t rgb, Align align = LEFT);
float textWidth(const char* words, float size);

void ellipse(float x, float y, float rx, float ry, uint32_t rgb, float angle = 0);
void box(float x, float y, float w, float h, float corner, uint32_t rgb);
void arc(float x, float y, float rx, float ry, float from, float to);  // adds to the path
uint32_t mix(uint32_t a, uint32_t b, float k);
}
