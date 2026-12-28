#include "gfx.h"
#include "font.h"
#include <cmath>

namespace gfx {
namespace {
constexpr int MAX_POINTS = 1600, MAX_PARTS = 256, MAX_WIDTH = 320, MAX_CROSS = 256, SUB = 4;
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
int minX, maxX, minY, maxY;  // the window
Matrix now = {1, 0, 0, 1, 0, 0}, stack[12];
int depth;
float opacity = 1;
Shape shape, outline;
struct { bool on; Matrix from; float x, y, r, size; } hole;  // the clip circle, and how to get back to its space

// Mixes a color into a pixel; k is 0 to 256.
inline void blend(uint16_t& pixel, uint32_t r, uint32_t g, uint32_t b, int k) {
  uint32_t old = pixel, or_ = (old >> 11) * 255 / 31, og = (old >> 5 & 63) * 255 / 63, ob = (old & 31) * 255 / 31;
  uint32_t nr = (or_ * (256 - k) + r * k) >> 8, ng = (og * (256 - k) + g * k) >> 8, nb = (ob * (256 - k) + b * k) >> 8;
  pixel = (nr >> 3) << 11 | (ng >> 2) << 5 | nb >> 3;
}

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
  static float high[MAX_PARTS], low[MAX_PARTS];  // lets each row skip the parts it doesn't touch
  for (int p = 0; p < s.parts; p++) {
    high[p] = 1e9f; low[p] = -1e9f;
    for (int i = s.start[p]; i < s.start[p + 1]; i++) { high[p] = fminf(high[p], s.y[i]); low[p] = fmaxf(low[p], s.y[i]); }
  }
  int y0 = top < minY ? minY : (int)top, y1 = bottom > maxY ? maxY : (int)ceilf(bottom);
  int left = west < minX ? minX : (int)west, right = east > maxX ? maxX : (int)ceilf(east);
  if (left >= right) return;
  uint32_t r = rgb >> 16, g = rgb >> 8 & 255, b = rgb & 255;
  static float cover[MAX_WIDTH];
  for (int y = y0; y < y1; y++) {
    for (int x = left; x < right; x++) cover[x] = 0;
    for (int k = 0; k < SUB; k++) {
      float sy = y + (k + .5f) / SUB, cx[MAX_CROSS];
      int8_t wind[MAX_CROSS];
      int n = 0;
      for (int p = 0; p < s.parts; p++) {
        if (high[p] > sy || low[p] < sy) continue;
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
      float amount = fminf(1, cover[x]) * opacity;
      if (hole.on && amount > 0) {
        float px = x + .5f, py = y + .5f;
        float dx = hole.from.a * px + hole.from.c * py + hole.from.e - hole.x, dy = hole.from.b * px + hole.from.d * py + hole.from.f - hole.y;
        amount *= fmaxf(0, fminf(1, (hole.r - sqrtf(dx * dx + dy * dy)) * hole.size + .5f));
      }
      int k = (int)(amount * 256);
      if (k <= 0) continue;
      blend(row[x], r, g, b, k);
    }
  }
}
}  // namespace

void target(uint16_t* pixels, int w, int h) { out = pixels; width = w; height = h; now = {1, 0, 0, 1, 0, 0}; depth = 0; opacity = 1; hole.on = false; noWindow(); }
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
void close() { if (shape.parts) { int i = shape.start[shape.parts - 1]; if (i < shape.points) shape.add(shape.x[i], shape.y[i]); } }
void path(const char* steps, const float* n) {
  begin();
  float x = 0, y = 0, cx = 0, cy = 0, sx = 0, sy = 0;
  for (const char* p = steps; *p; p++) {
    bool near = *p >= 'a';
    float ox = near ? x : 0, oy = near ? y : 0;
    char step = near ? *p - 32 : *p;
    if (step == 'Z') { close(); x = sx; y = sy; continue; }
    if (step == 'C') { cubic(ox + n[0], oy + n[1], ox + n[2], oy + n[3], ox + n[4], oy + n[5]); n += 4; }
    if (step == 'Q') { cx = ox + n[0]; cy = oy + n[1]; n += 2; }
    if (step == 'T') { cx = 2 * x - cx; cy = 2 * y - cy; }
    x = ox + n[0]; y = oy + n[1]; n += 2;
    if (step == 'M') { move(x, y); sx = x; sy = y; }
    if (step == 'L') line(x, y);
    if (step == 'Q' || step == 'T') quad(cx, cy, x, y); else { cx = x; cy = y; }
  }
}
void clip(float x, float y, float r) {
  float det = now.a * now.d - now.b * now.c;
  if (fabsf(det) < 1e-6f) return;
  Matrix m = {now.d / det, -now.b / det, -now.c / det, now.a / det, 0, 0};
  m.e = -(m.a * now.e + m.c * now.f); m.f = -(m.b * now.e + m.d * now.f);
  hole = {true, m, x, y, r, sqrtf(fabsf(det))};
}
void unclip() { hole.on = false; }
void window(float x, float y, float w, float h) {
  x += now.e; y += now.f;
  minX = (int)fmaxf(0, x); maxX = (int)fminf(width, x + w); minY = (int)fmaxf(0, y); maxY = (int)fminf(height, y + h);
}
void noWindow() { minX = minY = 0; maxX = width; maxY = height; }

const Glyph& glyph(char c) { return FONT[c < 32 || c > 126 ? '?' - 32 : c - 32]; }
float textWidth(const char* s, float size) {
  float w = 0;
  for (; *s; s++) w += glyph(*s).advance;
  return w * size / FONT_SIZE;
}
void text(float x, float y, const char* s, float size, uint32_t rgb, Align align) {
  float k = size / FONT_SIZE, back = 1 / k;  // back: how many stored pixels make one on screen
  x += now.e - (align == LEFT ? 0 : textWidth(s, size) * (align == CENTER ? .5f : 1));
  y = roundf(y + now.f) + FONT_TOP * k;
  uint32_t r = rgb >> 16, g = rgb >> 8 & 255, b = rgb & 255;
  for (; *s; s++) {
    const Glyph& c = glyph(*s);
    const uint8_t* shades = FONT_SHADES + c.start;
    float gx = x + c.left * k;
    x += c.advance * k;
    int x0 = (int)fmaxf(minX, floorf(gx)), x1 = (int)fminf(maxX, ceilf(gx + c.width * k));
    int y0 = (int)fmaxf(minY, floorf(y)), y1 = (int)fminf(maxY, ceilf(y + FONT_ROWS * k));
    for (int py = y0; py < y1; py++) for (int px = x0; px < x1; px++) {
      // average the stored pixels that this one covers
      float u0 = (px - gx) * back, v0 = (py - y) * back, u1 = u0 + back, v1 = v0 + back, sum = 0;
      for (int v = (int)fmaxf(0, floorf(v0)); v < FONT_ROWS && v < v1; v++) {
        float tall = fminf(v1, v + 1) - fmaxf(v0, v);
        for (int u = (int)fmaxf(0, floorf(u0)); u < c.width && u < u1; u++) {
          int i = v * c.width + u;
          sum += (i & 1 ? shades[i / 2] & 15 : shades[i / 2] >> 4) * tall * (fminf(u1, u + 1) - fmaxf(u0, u));
        }
      }
      int cover = (int)(sum * k * k / 15 * opacity * 256);
      if (cover > 0) blend(out[py * width + px], r, g, b, cover > 256 ? 256 : cover);
    }
  }
}
void fill(uint32_t rgb) { raster(shape, rgb); }
void stroke(uint32_t rgb, float w, bool flat) {
  shape.start[shape.parts] = shape.points;
  outline.reset();
  float h = w / 2;
  if (flat) {  // one ribbon: down one side and back up the other
    for (int p = 0; p < shape.parts; p++) {
      int from = shape.start[p], to = shape.start[p + 1] - 1;
      outline.part();
      for (int side = 1; side >= -1; side -= 2)
        for (int i = side > 0 ? from : to; i >= from && i <= to; i += side) {
          int a = i > from ? i - 1 : i, z = i < to ? i + 1 : i;
          float dx = shape.x[z] - shape.x[a], dy = shape.y[z] - shape.y[a], len = fmaxf(.001f, sqrtf(dx * dx + dy * dy));
          outline.add(shape.x[i] - dy / len * h * side, shape.y[i] + dx / len * h * side);
        }
    }
    raster(outline, rgb);
    return;
  }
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
void arc(float x, float y, float rx, float ry, float from, float to) {
  int n = 4 + (int)(fabsf(to - from) * 6);
  shape.part();
  for (int i = 0; i <= n; i++) { float a = from + (to - from) * i / n; shape.add(x + cosf(a) * rx, y + sinf(a) * ry); }
}
void box(float x, float y, float w, float h, float r, uint32_t rgb) {
  r = fminf(r, fminf(w, h) / 2);
  begin(); shape.part();
  for (int c = 0; c < 4; c++) {
    float ox = c == 0 || c == 3 ? x + w - r : x + r, oy = c < 2 ? y + h - r : y + r;
    for (int i = 0; i <= 6; i++) { float a = (c + i / 6.f) * TAU / 4; shape.add(ox + cosf(a) * r, oy + sinf(a) * r); }
  }
  fill(rgb);
}
uint32_t mix(uint32_t a, uint32_t b, float k) {
  k = k < 0 ? 0 : k > 1 ? 1 : k;
  uint32_t v = 0;
  for (int s = 16; s >= 0; s -= 8) { float p = a >> s & 255, q = b >> s & 255; v |= (uint32_t)(p + (q - p) * k + .5f) << s; }
  return v;
}
}  // namespace gfx
