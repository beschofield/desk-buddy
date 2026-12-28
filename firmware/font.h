// The letters gfx::text draws with: plain ASCII, from space to ~.
#pragma once
#include <cstdint>

constexpr float FONT_SIZE = 28;
struct Glyph { uint16_t start; uint8_t width; int8_t left; float advance; };
extern const int FONT_ROWS, FONT_TOP;  // height of every letter, and where its top sits from the middle of the line
extern const Glyph FONT[95];
extern const uint8_t FONT_SHADES[];  // two pixels a byte, row by row
