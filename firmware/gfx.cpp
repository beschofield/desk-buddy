#include "gfx.h"
#include <cmath>

namespace gfx {
namespace {
constexpr int MAX_POINTS = 1600, MAX_PARTS = 160, MAX_WIDTH = 320, MAX_CROSS = 64, SUB = 4;
constexpr float TAU = 6.2831853f;

struct Matrix { float a, b, c, d, e, f; };
struct Shape {
  float x[MAX_POINTS], y[MAX_POINTS];
  int start[MAX_PARTS + 1];
  int points, parts;
  void reset() { points = parts = 0; }
  void part() { if (parts < MAX_PARTS) start[parts++] = points; }
  void add(float px, float py) { if (points < MAX_POINTS) { x[points] = px; y[points++] = py; } }
};

uint16_t* out;
int width, height;
Matrix now = {1, 0, 0, 1, 0, 0}, stack[12];
int depth;
float opacity = 1;
Shape shape, outline;

// Scan the shape a row at a time, four thin slices per row, exact at the sides.
void raster(Shape& s, uint32_t rgb) {
  if (!s.points || opacity <= 0) return;
  s.start[s.parts] = s.points;
  for (int i = 0; i < s.points; i++) {
    float x = s.x[i], y = s.y[i];
    s.x[i] = now.a * x + now.c * y + now.e;
    s.y[i] = now.b * x + now.d * y + now.f;
  }
  float top = 1e9f, bottom = -1e9f, west = 1e9f, east = -1e9f;
  for (int i = 0; i < s.points; i++) { top = fminf(top, s.y[i]); bottom = fmaxf(bottom, s.y[i]); west = fminf(west, s.x[i]); east = fmaxf(east, s.x[i]); }
  int y0 = top < 0 ? 0 : (int)top, y1 = bottom > height ? height : (int)ceilf(bottom);
  int left = west < 0 ? 0 : (int)west, right = east > width ? width : (int)ceilf(east);
  uint32_t r = rgb >> 16, g = rgb >> 8 & 255, b = rgb & 255;
  static float cover[MAX_WIDTH];
  for (int y = y0; y < y1; y++) {
    for (int x = left; x < right; x++) cover[x] = 0;
    for (int k = 0; k < SUB; k++) {
      float sy = y + (k + .5f) / SUB, cx[MAX_CROSS];
      int8_t wind[MAX_CROSS];
      int n = 0;
      for (int p = 0; p < s.parts; p++) {
        int from = s.start[p], to = s.start[p + 1];
        for (int i = from, j = to - 1; i < to; j = i++) {
          bool down = s.y[j] <= sy;
          if (down == (s.y[i] <= sy) || n == MAX_CROSS) continue;
          float x = s.x[j] + (sy - s.y[j]) * (s.x[i] - s.x[j]) / (s.y[i] - s.y[j]);
          int at = n++;
          while (at && cx[at - 1] > x) { cx[at] = cx[at - 1]; wind[at] = wind[at - 1]; at--; }
          cx[at] = x; wind[at] = down ? 1 : -1;
        }
      }
      for (int i = 0, w = 0; i + 1 < n; i++) {
        w += wind[i];
        if (!w) continue;
        float a = fmaxf(0, cx[i]), z = fminf((float)width, cx[i + 1]);
        if (z <= a) continue;
        int ia = (int)a, iz = (int)z;
        if (ia == iz) { cover[ia] += (z - a) / SUB; continue; }
        cover[ia] += (ia + 1 - a) / SUB;
        for (int q = ia + 1; q < iz; q++) cover[q] += 1.f / SUB;
        if (iz < width) cover[iz] += (z - iz) / SUB;
      }
    }
    uint16_t* row = out + y * width;
    for (int x = left; x < right; x++) {
      int k = (int)(fminf(1, cover[x]) * opacity * 256);
      if (k <= 0) continue;
      uint32_t old = row[x], or_ = (old >> 11) * 255 / 31, og = (old >> 5 & 63) * 255 / 63, ob = (old & 31) * 255 / 31;
      uint32_t nr = (or_ * (256 - k) + r * k) >> 8, ng = (og * (256 - k) + g * k) >> 8, nb = (ob * (256 - k) + b * k) >> 8;
      row[x] = (nr >> 3) << 11 | (ng >> 2) << 5 | nb >> 3;
    }
  }
}
}  // namespace

void target(uint16_t* pixels, int w, int h) { out = pixels; width = w; height = h; now = {1, 0, 0, 1, 0, 0}; depth = 0; opacity = 1; }
void clear(uint32_t c) {
  uint16_t v = (c >> 19 & 31) << 11 | (c >> 10 & 63) << 5 | (c >> 3 & 31);
  for (int i = 0; i < width * height; i++) out[i] = v;
}
void save() { if (depth < 12) stack[depth++] = now; }
void restore() { if (depth) now = stack[--depth]; }
void translate(float x, float y) { now.e += now.a * x + now.c * y; now.f += now.b * x + now.d * y; }
void rotate(float r) {
  float c = cosf(r), s = sinf(r); Matrix m = now;
  now.a = m.a * c + m.c * s; now.b = m.b * c + m.d * s; now.c = m.c * c - m.a * s; now.d = m.d * c - m.b * s;
}
void scale(float x, float y) { now.a *= x; now.b *= x; now.c *= y; now.d *= y; }
void alpha(float a) { opacity = a < 0 ? 0 : a > 1 ? 1 : a; }

void begin() { shape.reset(); }
void move(float x, float y) { shape.part(); shape.add(x, y); }
void line(float x, float y) { shape.add(x, y); }
void quad(float cx, float cy, float x, float y) {
  if (!shape.points) return;
  float x0 = shape.x[shape.points - 1], y0 = shape.y[shape.points - 1];
  for (int i = 1; i <= 8; i++) { float t = i / 8.f, u = 1 - t; shape.add(u * u * x0 + 2 * u * t * cx + t * t * x, u * u * y0 + 2 * u * t * cy + t * t * y); }
}
void cubic(float ax, float ay, float bx, float by, float x, float y) {
  if (!shape.points) return;
  float x0 = shape.x[shape.points - 1], y0 = shape.y[shape.points - 1];
  for (int i = 1; i <= 12; i++) {
    float t = i / 12.f, u = 1 - t, p = u * u * u, q = 3 * u * u * t, r = 3 * u * t * t, s = t * t * t;
    shape.add(p * x0 + q * ax + r * bx + s * x, p * y0 + q * ay + r * by + s * y);
  }
}
void fill(uint32_t rgb) { raster(shape, rgb); }
void stroke(uint32_t rgb, float w) {
  shape.start[shape.parts] = shape.points;
  outline.reset();
  float h = w / 2;
  for (int p = 0; p < shape.parts; p++)
    for (int i = shape.start[p]; i < shape.start[p + 1]; i++) {
      float x = shape.x[i], y = shape.y[i];
      outline.part();
      for (int k = 0; k < 10; k++) outline.add(x + cosf(-k * TAU / 10) * h, y + sinf(-k * TAU / 10) * h);
      if (i == shape.start[p]) continue;
      float px = shape.x[i - 1], py = shape.y[i - 1], dx = x - px, dy = y - py, len = sqrtf(dx * dx + dy * dy);
      if (len < .01f) continue;
      float nx = -dy / len * h, ny = dx / len * h;
      outline.part();
      outline.add(px + nx, py + ny); outline.add(x + nx, y + ny); outline.add(x - nx, y - ny); outline.add(px - nx, py - ny);
    }
  raster(outline, rgb);
}
void ellipse(float x, float y, float rx, float ry, uint32_t rgb, float angle) {
  begin(); shape.part();
  float c = cosf(angle), s = sinf(angle);
  int n = rx > 20 || ry > 20 ? 40 : 24;
  for (int i = 0; i < n; i++) { float px = cosf(i * TAU / n) * rx, py = sinf(i * TAU / n) * ry; shape.add(x + px * c - py * s, y + px * s + py * c); }
  fill(rgb);
}
uint32_t mix(uint32_t a, uint32_t b, float k) {
  k = k < 0 ? 0 : k > 1 ? 1 : k;
  uint32_t v = 0;
  for (int s = 16; s >= 0; s -= 8) { float p = a >> s & 255, q = b >> s & 255; v |= (uint32_t)(p + (q - p) * k + .5f) << s; }
  return v;
}
}  // namespace gfx
