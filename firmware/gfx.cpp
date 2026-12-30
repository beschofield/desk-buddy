// The board's chip has no hardware for decimals, so all the heavy work here is in whole numbers.
// "Fixed" numbers count 65536ths of a pixel.
#include "gfx.h"
#include "font.h"
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace gfx {
namespace {
constexpr int MAX_POINTS = 1600, MAX_PARTS = 256, MAX_WIDTH = 320, MAX_HEIGHT = 1024, SUB = 4;
typedef int32_t Fixed;
constexpr Fixed ONE = 65536;

struct Matrix { float a, b, c, d, e, f; };
struct Shape {
  Fixed x[MAX_POINTS], y[MAX_POINTS];
  int start[MAX_PARTS + 1];
  int points, parts;
  void reset() { points = parts = 0; }
  void part() { if (parts < MAX_PARTS) start[parts++] = points; }
  void add(Fixed px, Fixed py) { if (points < MAX_POINTS) { x[points] = px; y[points++] = py; } }
};
struct Edge { Fixed x, step; int16_t end, next; int32_t wind; };  // step: how far x moves in each slice

uint16_t* out;
int width, height;
int minX, maxX, minY, maxY;  // the window
Matrix now = {1, 0, 0, 1, 0, 0}, stack[12];
int depth;
int opacity = 256;
Shape shape, outline;
struct { bool on; Matrix from; float x, y, r, size; } hole;  // the clip circle, and how to get back to its space

inline Fixed fixed(float v) { return (Fixed)(v * 65536.f); }
inline Fixed times(Fixed a, int32_t b, int bits) { return (Fixed)(((int64_t)a * b) >> bits); }

// Points around a circle, worked out once. The numbers count 2^30ths.
constexpr int WHOLE = 30;
template <int N> struct Circle {
  int32_t c[N], s[N];
  Circle() { for (int i = 0; i < N; i++) { c[i] = lround(cos(i * 6.283185307179586 / N) * (1 << WHOLE)); s[i] = lround(sin(i * 6.283185307179586 / N) * (1 << WHOLE)); } }
};
const Circle<10> dot;
const Circle<24> circle24;
const Circle<40> circle40;

// Mixes a color into a pixel; k is 0 to 256.
inline void blend(uint16_t& pixel, uint32_t r, uint32_t g, uint32_t b, int k) {
  uint32_t old = pixel, or_ = (old >> 11) * 255 / 31, og = (old >> 5 & 63) * 255 / 63, ob = (old & 31) * 255 / 31;
  uint32_t nr = (or_ * (256 - k) + r * k) >> 8, ng = (og * (256 - k) + g * k) >> 8, nb = (ob * (256 - k) + b * k) >> 8;
  pixel = (nr >> 3) << 11 | (ng >> 2) << 5 | nb >> 3;
}

// How far x moves for each slice down an edge: dx / dy / SUB.
inline Fixed slope(Fixed dx, Fixed dy) {
  if (dy < 4 * ONE && abs(dx) < 4 * ONE) {  // short edges, which are most of them, can use the chip's quick division
    int spare = __builtin_clz(abs(dx) | 1) - 1;
    int32_t q = (dx << spare) / dy;
    return spare >= 14 ? q >> (spare - 14) : q << (14 - spare);
  }
  return (Fixed)(((int64_t)dx << 14) / dy);
}

// Draws one row. Change holds how the cover differs from the pixel before; a full pixel adds up to ONE.
void paint(int y, int x, int end, const int32_t* change, uint32_t rgb) {
  uint32_t r = rgb >> 16, g = rgb >> 8 & 255, b = rgb & 255;
  const uint16_t solid = (r >> 3) << 11 | (g >> 2) << 5 | b >> 3;
  uint16_t* row = out + y * width;
  int32_t cover = 0;
  if (hole.on) {
    float px = x + .5f, py = y + .5f;
    Fixed dx = fixed(hole.from.a * px + hole.from.c * py + hole.from.e - hole.x), dy = fixed(hole.from.b * px + hole.from.d * py + hole.from.f - hole.y);
    const Fixed ax = fixed(hole.from.a), ay = fixed(hole.from.b);
    const float half = .5f / hole.size;
    const int64_t inside = hole.r > half ? (int64_t)fixed(hole.r - half) * fixed(hole.r - half) : -1, outside = (int64_t)fixed(hole.r + half) * fixed(hole.r + half);
    for (; x < end; x++, dx += ax, dy += ay) {
      cover += change[x];
      int k = ((cover > ONE ? ONE : cover) * opacity) >> 16;
      if (k <= 0) continue;
      int64_t far = (int64_t)dx * dx + (int64_t)dy * dy;
      if (far >= outside) continue;
      if (far > inside) k = (int)(k * ((hole.r - sqrtf((float)far) / 65536.f) * hole.size + .5f));
      if (k > 0) blend(row[x], r, g, b, k);
    }
    return;
  }
  while (x < end) {
    cover += change[x];
    int run = x + 1;
    while (run < end && !change[run]) run++;  // everything up to here is covered just as much
    int k = ((cover > ONE ? ONE : cover) * opacity) >> 16;
    if (k >= 256) for (; x < run; x++) row[x] = solid;
    else if (k > 0) for (; x < run; x++) blend(row[x], r, g, b, k);
    x = run;
  }
}

// Scan the shape a row at a time, four thin slices per row, exact at the sides.
void raster(Shape& s, uint32_t rgb) {
  if (!s.points || opacity <= 0) return;
  s.start[s.parts] = s.points;
  {
    const int32_t a = (int32_t)(now.a * (1 << 24)), b = (int32_t)(now.b * (1 << 24)), c = (int32_t)(now.c * (1 << 24)), d = (int32_t)(now.d * (1 << 24));
    const Fixed e = fixed(now.e), f = fixed(now.f);
    if (!b && !c) for (int i = 0; i < s.points; i++) { s.x[i] = times(s.x[i], a, 24) + e; s.y[i] = times(s.y[i], d, 24) + f; }
    else for (int i = 0; i < s.points; i++) {
      Fixed x = s.x[i], y = s.y[i];
      s.x[i] = (Fixed)(((int64_t)a * x + (int64_t)c * y) >> 24) + e;
      s.y[i] = (Fixed)(((int64_t)b * x + (int64_t)d * y) >> 24) + f;
    }
  }
  Fixed top = INT32_MAX, bottom = INT32_MIN, west = INT32_MAX, east = INT32_MIN;
  for (int i = 0; i < s.points; i++) {
    Fixed x = s.x[i], y = s.y[i];
    if (y < top) top = y;
    if (y > bottom) bottom = y;
    if (x < west) west = x;
    if (x > east) east = x;
  }
  int y0 = top >> 16, y1 = (bottom >> 16) + 1, left = west >> 16, right = (east >> 16) + 1;
  if (y0 < minY) y0 = minY;
  if (y1 > maxY) y1 = maxY;
  if (left < minX) left = minX;
  if (right > maxX) right = maxX;
  if (left >= right || y0 >= y1) return;

  // Sort the edges by the slice they start in
  static Edge edges[MAX_POINTS];
  static int16_t first[MAX_HEIGHT * SUB];
  const int from = y0 * SUB, to = y1 * SUB;
  memset(first + from, 0xff, (to - from) * sizeof *first);
  int count = 0;
  for (int p = 0; p < s.parts; p++)
    for (int i = s.start[p], j = s.start[p + 1] - 1; i < s.start[p + 1]; j = i++) {
      int a = j, b = i;
      if (s.y[a] == s.y[b]) continue;
      bool down = s.y[a] < s.y[b];
      if (!down) { a = i; b = j; }
      int begins = (s.y[a] + 8191) >> 14, ends = (s.y[b] + 8191) >> 14;  // slice n is at height n / 4 + 1 / 8
      if (begins < from) begins = from;
      if (ends > to) ends = to;
      if (begins >= ends) continue;
      Edge& e = edges[count];
      Fixed dy = s.y[b] - s.y[a], past = begins * 16384 + 8192 - s.y[a];
      e.step = slope(s.x[b] - s.x[a], dy);
      e.x = s.x[a] + times(past, e.step, 14);
      e.end = ends; e.wind = down ? 1 : -1; e.next = first[begins]; first[begins] = count++;
    }

  static int32_t change[MAX_WIDTH + 2];
  static Edge* active[MAX_POINTS];
  int n = 0;
  const Fixed low = left * ONE, high = right * ONE;
  for (int y = y0, slice = from; y < y1; y++) {
    int begin = right, finish = left;
    for (int k = 0; k < SUB; k++, slice++) {
      int kept = 0;
      for (int i = 0; i < n; i++) if (active[i]->end > slice) active[kept++] = active[i];
      n = kept;
      for (int i = first[slice]; i >= 0; i = edges[i].next) active[n++] = &edges[i];
      if (!n) continue;
      for (int i = 1; i < n; i++) {
        Edge* e = active[i];
        int at = i;
        while (at && active[at - 1]->x > e->x) { active[at] = active[at - 1]; at--; }
        active[at] = e;
      }
      for (int i = 0; i < n;) {
        Fixed a = active[i]->x;
        int w = active[i++]->wind;
        while (i < n && (w += active[i]->wind)) i++;
        if (i == n) break;
        Fixed z = active[i++]->x;
        if (a < low) a = low;
        if (z > high) z = high;
        if (z <= a) continue;
        int ia = a >> 16, iz = z >> 16, fa = (a & 0xffff) >> 2, fz = (z & 0xffff) >> 2;
        change[ia] += ONE / SUB - fa; change[ia + 1] += fa;
        change[iz] -= ONE / SUB - fz; change[iz + 1] -= fz;
        if (ia < begin) begin = ia;
        if (iz >= finish) finish = iz + 1;
      }
      for (int i = 0; i < n; i++) active[i]->x += active[i]->step;
    }
    if (begin >= finish) continue;
    paint(y, begin, finish > right ? right : finish, change, rgb);
    memset(change + begin, 0, (finish + 1 - begin) * sizeof *change);
  }
}

void quadTo(Fixed cx, Fixed cy, Fixed x, Fixed y) {
  if (!shape.points) return;
  const int64_t x0 = shape.x[shape.points - 1], y0 = shape.y[shape.points - 1];
  for (int i = 1; i <= 8; i++) {
    int p = (8 - i) * (8 - i), q = 2 * i * (8 - i), r = i * i;
    shape.add((p * x0 + (int64_t)q * cx + (int64_t)r * x) >> 6, (p * y0 + (int64_t)q * cy + (int64_t)r * y) >> 6);
  }
}
void cubicTo(Fixed ax, Fixed ay, Fixed bx, Fixed by, Fixed x, Fixed y) {
  if (!shape.points) return;
  const int64_t x0 = shape.x[shape.points - 1], y0 = shape.y[shape.points - 1];
  for (int i = 1; i <= 12; i++) {
    constexpr int EACH = (1 << 28) / (12 * 12 * 12);
    int u = 12 - i, q = 3 * u * u * i * EACH, r = 3 * u * i * i * EACH, t = i * i * i * EACH, p = (1 << 28) - q - r - t;
    shape.add((p * x0 + (int64_t)q * ax + (int64_t)r * bx + (int64_t)t * x) >> 28, (p * y0 + (int64_t)q * ay + (int64_t)r * by + (int64_t)t * y) >> 28);
  }
}

// The sideways step from the middle of a line to its edge.
bool sideways(Fixed dx, Fixed dy, Fixed half, Fixed& nx, Fixed& ny) {
  uint32_t big = abs(dx) | abs(dy);
  if (!big) { nx = ny = 0; return false; }
  int spare = __builtin_clz(big) - 17;  // leaves 15 digits
  int32_t x = spare >= 0 ? dx << spare : dx >> -spare, y = spare >= 0 ? dy << spare : dy >> -spare;
  uint32_t left = x * x + y * y, root = 0;
  for (uint32_t bit = 1u << 30; bit; bit >>= 2) {  // square root
    if (left >= root + bit) { left -= root + bit; root = root / 2 + bit; } else root /= 2;
  }
  nx = -times(half, y * 32768 / (int32_t)root, 15);
  ny = times(half, x * 32768 / (int32_t)root, 15);
  return big >= 655;
}
}  // namespace

void target(uint16_t* pixels, int w, int h) { out = pixels; width = w; height = h; now = {1, 0, 0, 1, 0, 0}; depth = 0; opacity = 256; hole.on = false; noWindow(); }
void clear(uint32_t c) {
  uint16_t v = (c >> 19 & 31) << 11 | (c >> 10 & 63) << 5 | (c >> 3 & 31);
  if (!v) { memset(out, 0, width * height * 2); return; }
  for (int i = 0; i < width * height; i++) out[i] = v;
}
void save() { if (depth < 12) stack[depth++] = now; }
void restore() { if (depth) now = stack[--depth]; }
void translate(float x, float y) { now.e += now.a * x + now.c * y; now.f += now.b * x + now.d * y; }
void rotate(float r) {
  if (r == 0) return;
  float c = cosf(r), s = sinf(r); Matrix m = now;
  now.a = m.a * c + m.c * s; now.b = m.b * c + m.d * s; now.c = m.c * c - m.a * s; now.d = m.d * c - m.b * s;
}
void scale(float x, float y) { now.a *= x; now.b *= x; now.c *= y; now.d *= y; }
void alpha(float a) { opacity = a <= 0 ? 0 : a >= 1 ? 256 : (int)(a * 256); }

void begin() { shape.reset(); }
void move(float x, float y) { shape.part(); shape.add(fixed(x), fixed(y)); }
void line(float x, float y) { shape.add(fixed(x), fixed(y)); }
void quad(float cx, float cy, float x, float y) { quadTo(fixed(cx), fixed(cy), fixed(x), fixed(y)); }
void cubic(float ax, float ay, float bx, float by, float x, float y) { cubicTo(fixed(ax), fixed(ay), fixed(bx), fixed(by), fixed(x), fixed(y)); }
void close() { if (shape.parts) { int i = shape.start[shape.parts - 1]; if (i < shape.points) shape.add(shape.x[i], shape.y[i]); } }
void path(const char* steps, const float* n) {
  begin();
  Fixed x = 0, y = 0, cx = 0, cy = 0, sx = 0, sy = 0;
  for (const char* p = steps; *p; p++) {
    bool near = *p >= 'a';
    Fixed ox = near ? x : 0, oy = near ? y : 0;
    char step = near ? *p - 32 : *p;
    if (step == 'Z') { close(); x = sx; y = sy; continue; }
    if (step == 'C') { cubicTo(ox + fixed(n[0]), oy + fixed(n[1]), ox + fixed(n[2]), oy + fixed(n[3]), ox + fixed(n[4]), oy + fixed(n[5])); n += 4; }
    if (step == 'Q') { cx = ox + fixed(n[0]); cy = oy + fixed(n[1]); n += 2; }
    if (step == 'T') { cx = 2 * x - cx; cy = 2 * y - cy; }
    x = ox + fixed(n[0]); y = oy + fixed(n[1]); n += 2;
    if (step == 'M') { shape.part(); shape.add(x, y); sx = x; sy = y; }
    if (step == 'L') shape.add(x, y);
    if (step == 'Q' || step == 'T') quadTo(cx, cy, x, y); else { cx = x; cy = y; }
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

// Which stored pixels one on screen is made from, and how much of each (256 is all of it).
struct Span { int16_t from, count, part[6]; };
void span(Span& s, Fixed start, Fixed size, int limit) {
  Fixed end = start + size;
  int i = start < 0 ? 0 : start >> 16;
  s.from = i; s.count = 0;
  for (; i < limit && i * ONE < end && s.count < 6; i++) {
    Fixed a = start > i * ONE ? start : i * ONE, z = end < (i + 1) * ONE ? end : (i + 1) * ONE;
    s.part[s.count++] = (z - a) >> 8;
  }
}
void text(float x, float y, const char* s, float size, uint32_t rgb, Align align) {
  float k = size / FONT_SIZE;
  const Fixed back = fixed(1 / k);  // how many stored pixels make one on screen
  const int full = (int)(k * k * 256 / 15 * 4096);
  x += now.e - (align == LEFT ? 0 : textWidth(s, size) * (align == CENTER ? .5f : 1));
  y = roundf(y + now.f) + FONT_TOP * k;
  uint32_t r = rgb >> 16, g = rgb >> 8 & 255, b = rgb & 255;
  const int y0 = (int)fmaxf(minY, floorf(y)), y1 = (int)fminf(maxY, ceilf(y + FONT_ROWS * k));
  const Fixed startY = fixed((y0 - y) / k);
  static Span across[MAX_WIDTH];
  for (; *s; s++) {
    const Glyph& c = glyph(*s);
    const uint8_t* shades = FONT_SHADES + c.start;
    float gx = x + c.left * k;
    x += c.advance * k;
    int x0 = (int)fmaxf(minX, floorf(gx)), x1 = (int)fminf(maxX, ceilf(gx + c.width * k));
    if (x0 >= x1) continue;
    Fixed u = fixed((x0 - gx) / k), v = startY;
    for (int px = x0; px < x1; px++, u += back) span(across[px], u, back, c.width);
    for (int py = y0; py < y1; py++, v += back) {
      Span down;
      span(down, v, back, FONT_ROWS);
      for (int px = x0; px < x1; px++) {  // average the stored pixels that this one covers
        const Span& wide = across[px];
        uint32_t sum = 0;
        for (int j = 0; j < down.count; j++) {
          uint32_t line = 0;
          for (int i = 0, at = (down.from + j) * c.width + wide.from; i < wide.count; i++, at++)
            line += (at & 1 ? shades[at / 2] & 15 : shades[at / 2] >> 4) * wide.part[i];
          sum += line * down.part[j];
        }
        if (!sum) continue;
        int cover = (int)(((int64_t)sum * full) >> 28);
        cover = (cover > 256 ? 256 : cover) * opacity >> 8;
        if (cover > 0) blend(out[py * width + px], r, g, b, cover);
      }
    }
  }
}
void fill(uint32_t rgb) { raster(shape, rgb); }
void stroke(uint32_t rgb, float w, bool flat) {
  shape.start[shape.parts] = shape.points;
  outline.reset();
  const Fixed h = fixed(w / 2);
  Fixed nx, ny;
  if (flat) {  // one ribbon: down one side and back up the other
    for (int p = 0; p < shape.parts; p++) {
      int from = shape.start[p], to = shape.start[p + 1] - 1;
      outline.part();
      for (int side = 1; side >= -1; side -= 2)
        for (int i = side > 0 ? from : to; i >= from && i <= to; i += side) {
          int a = i > from ? i - 1 : i, z = i < to ? i + 1 : i;
          sideways(shape.x[z] - shape.x[a], shape.y[z] - shape.y[a], h, nx, ny);
          outline.add(shape.x[i] + nx * side, shape.y[i] + ny * side);
        }
    }
    raster(outline, rgb);
    return;
  }
  Fixed roundX[10], roundY[10];
  for (int k = 0; k < 10; k++) { roundX[k] = times(h, dot.c[k], WHOLE); roundY[k] = -times(h, dot.s[k], WHOLE); }
  for (int p = 0; p < shape.parts; p++)
    for (int i = shape.start[p]; i < shape.start[p + 1]; i++) {
      Fixed x = shape.x[i], y = shape.y[i];
      outline.part();
      for (int k = 0; k < 10; k++) outline.add(x + roundX[k], y + roundY[k]);
      if (i == shape.start[p]) continue;
      Fixed px = shape.x[i - 1], py = shape.y[i - 1];
      if (!sideways(x - px, y - py, h, nx, ny)) continue;
      outline.part();
      outline.add(px + nx, py + ny); outline.add(x + nx, y + ny); outline.add(x - nx, y - ny); outline.add(px - nx, py - ny);
    }
  raster(outline, rgb);
}
void ellipse(float x, float y, float rx, float ry, uint32_t rgb, float angle) {
  begin(); shape.part();
  const bool big = rx > 20 || ry > 20;
  const int n = big ? 40 : 24;
  const int32_t *cs = big ? circle40.c : circle24.c, *sn = big ? circle40.s : circle24.s;
  const Fixed mx = fixed(x), my = fixed(y), w = fixed(rx), h = fixed(ry);
  if (angle == 0) for (int i = 0; i < n; i++) shape.add(mx + times(w, cs[i], WHOLE), my + times(h, sn[i], WHOLE));
  else {
    const int32_t c = (int32_t)(cosf(angle) * (1 << 24)), s = (int32_t)(sinf(angle) * (1 << 24));
    for (int i = 0; i < n; i++) {
      Fixed px = times(w, cs[i], WHOLE), py = times(h, sn[i], WHOLE);
      shape.add(mx + times(px, c, 24) - times(py, s, 24), my + times(px, s, 24) + times(py, c, 24));
    }
  }
  fill(rgb);
}
void arc(float x, float y, float rx, float ry, float from, float to) {
  const int n = 4 + (int)(fabsf(to - from) * 6);
  const float each = (to - from) / n;
  const int32_t c = (int32_t)(cosf(each) * (1 << 28)), s = (int32_t)(sinf(each) * (1 << 28));
  int32_t px = (int32_t)(cosf(from) * (1 << 28)), py = (int32_t)(sinf(from) * (1 << 28));
  const Fixed mx = fixed(x), my = fixed(y), w = fixed(rx), h = fixed(ry);
  shape.part();
  for (int i = 0; i <= n; i++) {  // turns the last point a little to get the next
    shape.add(mx + times(w, px, 28), my + times(h, py, 28));
    int32_t turned = times(px, c, 28) - times(py, s, 28);
    py = times(px, s, 28) + times(py, c, 28); px = turned;
  }
}
void box(float x, float y, float w, float h, float r, uint32_t rgb) {
  r = fminf(r, fminf(w, h) / 2);
  begin(); shape.part();
  const Fixed round = fixed(r), west = fixed(x + r), east = fixed(x + w - r), north = fixed(y + r), south = fixed(y + h - r);
  for (int c = 0; c < 4; c++)
    for (int i = 0; i <= 6; i++) {
      int at = (c * 6 + i) % 24;
      shape.add((c == 0 || c == 3 ? east : west) + times(round, circle24.c[at], WHOLE), (c < 2 ? south : north) + times(round, circle24.s[at], WHOLE));
    }
  fill(rgb);
}
uint32_t mix(uint32_t a, uint32_t b, float k) {
  if (!(k > 0)) return a;
  if (k >= 1) return b;
  const int32_t part = fixed(k);
  uint32_t v = 0;
  for (int s = 16; s >= 0; s -= 8) { int32_t p = a >> s & 255, q = b >> s & 255; v |= (uint32_t)(p * ONE + (q - p) * part + ONE / 2) >> 16 << s; }
  return v;
}
}  // namespace gfx
