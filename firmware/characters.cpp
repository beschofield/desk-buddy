#include "characters.h"
#include "gfx.h"
#include <cmath>
#include <initializer_list>

const Pose POSES[MOODS] = {
  {.35f, .35f, 0, 0, 0, 0}, {1, 1, 0, 0, 0, 0}, {1, 1, 1, 0, 0, 0},
  {.2f, .3f, 0, .25f, 0, 0}, {0, 0, 0, .55f, .18f, 0}, {0, 0, 0, 1, 1, 0},
};

namespace {
constexpr float PI = 3.1415927f, TAU = 2 * PI;
struct Two { float a, b; };
struct Three { float a, b, c; };

// The buddy being drawn. The seed keeps two buddies from swaying in step.
Pose p;
Mood mood;
float t, seed;

using gfx::mix;
bool glad() { return mood == HAPPY || mood == SURPRISED; }
float sway(float speed = 2, float amount = .1f) { return sinf(t * speed + seed) * amount; }
float flick(int k) { return sway(1.7f + k * .2f, .05f) + (mood == HAPPY ? sinf(t * 12 + k) * .16f : 0); }
float grow() { return .88f + .42f * p.bloom; }
float lang(int side, float base = .75f) { return side * (base - .12f * p.perk + 1.5f * p.droop + (mood == HAPPY ? sinf(t * 13) * .22f : 0)) + sway(); }
float flap() { return sinf(t * (mood == HAPPY ? 11 : 3.2f)) * (mood == SLEEPY ? 2 : 7) * (1 - .4f * p.droop) - 9 * p.pop + 12 * p.droop; }
uint32_t c(uint32_t rgb, uint32_t dry = 0x8d7f5c) { return mix(rgb, dry, p.fade * .62f); }  // colors fade when thirsty

void ell(float x, float y, float rx, float ry, uint32_t rgb, float turn = 0) { gfx::ellipse(x, y, fmaxf(.1f, rx), fmaxf(.1f, ry), rgb, turn); }
void box(float x, float y, float w, float h, float corner, uint32_t rgb) { gfx::box(x, y, w, h, corner, rgb); }
void ring(float x, float y, float rx, float ry, float from, float to, uint32_t rgb, float w, bool flat = false) {
  gfx::begin(); gfx::arc(x, y, rx, ry, from, to); gfx::stroke(rgb, w, flat);
}
// Path steps are explained in gfx.h
template <class... N> void path(const char* steps, uint32_t rgb, N... n) { const float v[] = {(float)n...}; gfx::path(steps, v); gfx::fill(rgb); }
template <class... N> void line(const char* steps, uint32_t rgb, float w, N... n) { const float v[] = {(float)n...}; gfx::path(steps, v); gfx::stroke(rgb, w); }
template <class F> void at(float x, float y, float turn, F draw, float sx, float sy) {
  gfx::save(); gfx::translate(x, y); gfx::rotate(turn); gfx::scale(sx, sy); draw(); gfx::restore();
}
template <class F> void at(float x, float y, float turn, F draw, float s = 1) { at(x, y, turn, draw, s, s); }

void leaf(float x, float y, float len, float w, float turn, uint32_t rgb) {
  at(x, y, turn, [&] { path("MQQ", rgb, 0, 0, w, -len * .5f, 0, -len, -w, -len * .5f, 0, 0); });
}
void nose(float y, uint32_t rgb, float w) { ell(0, y, w, w * .68f, rgb); }
void beak(float y, uint32_t rgb) {
  if (glad()) path("MLLZ", 0xa83a24, -6, y + 3, 6, y + 3, 0, y + 12);
  path("MQLZ", c(rgb), -9, y, 0, y - 8, 9, y, 0, y + 7);
}

struct Look { uint32_t cheek = 0; float gap = 14; bool noeyes = false, nomouth = false, flat = false; };  // gap: middle to each eye. Flat eyes have no shine
void face(float x, float y, float s, uint32_t ink, Look o = {}) {
  at(x, y, 0, [&] {
    if (o.cheek) {
      gfx::alpha(glad() ? 1 : .55f * (1 - p.fade));
      for (int k : {-1, 1}) ell(k * (o.gap + 10), 9, 5.5f, 3.6f, o.cheek);
      gfx::alpha(1);
    }
    if (!o.noeyes) for (int k : {-1, 1}) {
      float e = k * o.gap;
      if (glad()) line("MQ", ink, 3.8f, e - 6, 2, e, -9, e + 6, 2);
      else if (mood == SLEEPY) line("MQ", ink, 3.4f, e - 6, -1, e, 5, e + 6, -1);
      else if (mood == DIZZY) at(e, -1, t * 5 * k, [&] {
        gfx::begin(); gfx::move(0, 0);
        for (int i = 1; i < 15; i++) gfx::line(cosf(i * .75f) * i * .56f, sinf(i * .75f) * i * .56f);
        gfx::stroke(ink, 2.4f);
      });
      else if (mood == THIRSTY) { ell(e, 1, 4.6f, 5, ink); line("ML", ink, 3, k * (o.gap - 6), -10, k * (o.gap + 6), -5); }
      else if (fmodf(t + seed * 1.7f, 3.6f) < .13f) line("ML", ink, 3.4f, e - 5, 0, e + 5, 0);
      else { ell(e + p.look, -1, 5.2f, 7.4f, ink); if (!o.flat) ell(e + p.look + 1.7f, -4, 1.9f, 1.9f, 0xffffff); }
    }
    if (o.nomouth) return;
    if (glad()) path("MQZ", ink, -8, 8, 0, 23, 8, 8);
    else if (mood == DIZZY) line("MQT", ink, 3, -9, 13, -4.5f, 7, 0, 13, 9, 13);
    else if (mood == SLEEPY) ell(0, 11, 2.6f, 2 + sinf(t * 2) * 1.2f, ink);
    else if (mood == THIRSTY) line("MQ", ink, 3, -5, 14, 0, 8, 5, 14);
    else line("MQ", ink, 3.2f, -5 + p.look, 9, p.look, 14, 5 + p.look, 9);
  }, s);
}

void sealFace(uint32_t muzzle) {
  const uint32_t ink = 0x182a3d;
  ell(-7, 8, 10, 7.5f, muzzle); ell(7, 8, 10, 7.5f, muzzle);
  line("MlMlMlMl", c(0xf4f8fc), 1.7f, -15, 7, -11, -2, -15, 11, -11, 2, 15, 7, 11, -2, 15, 11, 11, 2);
  face(0, -2, 1, ink, {.cheek = 0xff9fb0, .gap = 15});
  ell(0, 3, 4.6f, 3.2f, ink);
}
void manaFace(uint32_t muzzle) {
  const uint32_t ink = 0x22303a;
  ell(0, 9, 23, 14, muzzle);
  face(0, -9, .86f, ink, {.cheek = 0xff9fb0, .gap = 21, .nomouth = true});
  for (int k : {-1, 1}) { ell(k * 6, 3, 2.2f, 1.7f, ink); ell(k * 15, 8, 1.2f, 1.2f, ink); ell(k * 12, 13, 1.2f, 1.2f, ink); }
  face(0, 5, .95f, ink, {.noeyes = true});
}
void hippoHead(uint32_t skin, uint32_t muzzle, uint32_t ink) {
  for (int k : {-1, 1}) at(k * 21, -25, k * (.35f + .7f * p.droop) + flick(k) * 1.6f, [&] { ell(0, -5, 7.5f, 9, skin); ell(0, -4, 3.8f, 5.5f, c(0xffb0c4)); });
  ell(0, -9, 30, 23, skin); ell(0, 11, 35, 19, muzzle);
  face(0, -13, .95f, ink, {.nomouth = true});
  ell(-11, 1, 3, 2.3f, ink); ell(11, 1, 3, 2.3f, ink);
  if (!glad()) { face(0, 8, 1.1f, ink, {.cheek = 0xff9fb0, .gap = 16, .noeyes = true}); return; }
  path("MQQQ", ink, -22, 9, 0, 13, 22, 9, 20, 29, 0, 29, -20, 29, -22, 9);
  ell(0, 24, 11, 4.5f, 0xff8fa3);
  for (int k : {-1, 1}) { box(k * 12 - 3.5f, 10, 7, 7, 2, 0xffffff); ell(k * 28, 8, 4.5f, 3, 0xff9fb0); }
}
void ray(float f, float w, float h, uint32_t rgb) {
  path("MCCCCZ", rgb, 0, -h, w * .36f, -h + 1, w * .72f, -h * .5f + f * .4f, w, f, w * .7f, h * .5f + f * .3f, w * .36f, h - 2, 0, h,
       -w * .36f, h - 2, -w * .7f, h * .5f + f * .3f, -w, f, -w * .72f, -h * .5f + f * .4f, -w * .36f, -h + 1, 0, -h);
}

void peaTrio() {
  path("MCQ", c(0x2f8a48), -64, -12, -46, 38, 46, 38, 64, -12, 0, 6, -64, -12);
  for (int i = 0; i < 3; i++) {
    auto x = 31*(i-1);
    auto y = -6-(i == 1 ? 0 : 4)-24*p.pop*(i == 1 ? 1.25f : .9f)-(mood == HAPPY ? fmaxf(0, sinf(t*8-i*1.1f))*17 : 0)+9*p.droop;
    ell(x, y, 17, 17, c(i == 1 ? 0xbdf06f : 0xa5e35c));
    auto s0 = seed;
    seed += i*2.3f;
    face(x, y-3, .62f, 0x1c4310, {.gap = 10});
    seed = s0;
  }
  auto q = mood == SLEEPY ? -22 : 22;
  path("MCQ", c(0x4bb85f), -66, -14, -48, 42, 48, 42, 66, -14, 0, q+18, -66, -14);
  line("Mq", c(0x4bb85f), 5, -64, -13, -7, -2, -9, -9);
}

void seedling() {
  line("MQ", c(0x5a9e35), 4.5f, 0, -32, sway(2, 3), -44, 0, -50);
  path("MCCC", c(0xffcf6b), 0, -38, 12, -24, 36, -10, 36, 10, 36, 40, -36, 40, -36, 10, -36, -10, -12, -24, 0, -38);
  leaf(0, -49, 29*grow(), 17*grow(), lang(-1, .95f), c(0x8fd14f));
  leaf(0, -49, 29*grow(), 17*grow(), lang(1, .95f), c(0x6fbb3c));
  face(0, 8, 1, 0x4a2c05, {.cheek = 0xf58b63});
}

void dandelion() {
  line("MQ", c(0x6cb552), 5, 0, 20, sway(2, 5), 40, 0, 52);
  auto len = (mood == SLEEPY ? 9 : 18)*(1-.5f*p.pop)*(1-.3f*p.droop);
  auto y = fmaxf(0, (p.bloom-.45f)/.55f)*(1-p.pop);
  for (int i = 0; i < 26; i++) {
    auto a = i*TAU/26+sway(1.3f, .05f);
    auto l = len+(i%2 ? 0 : 5)+(mood == HAPPY ? sinf(t*10+i)*2 : 0);
    auto x = cosf(a);
    auto z = sinf(a);
    if (mood == THIRSTY && i%3 == 0) continue;
    line("ML", mix(c(0xcfd8ea), 0xffc928, y), 1.6f+4*y, x*22, z*22, x*(22+l), z*(22+l));
    if (l>7) ell(x*(23+l), z*(23+l), 3.4f, 3.4f, mix(c(0xffffff), 0xffe04a, y));
  }
  ell(0, 0, 24, 24, mix(c(0xe9e2cf), 0xffb91f, y));
  face(0, -3, .85f, 0x40341c, {.cheek = 0xff9f86, .gap = 11});
}

void cactus() {
  auto G = c(0x4fb477);
  auto u = 8+20*p.perk-34*p.droop+(mood == HAPPY ? sinf(t*12)*5 : 0);
  line("MLQL", G, 14, -24, 6, -40, 6, -43, 6, -43, 6-u*.4f, -43, 2-u);
  line("MLQL", G, 14, 24, -2, 40, -2, 43, -2, 43, -2-u*.4f, 43, -6-u);
  box(-28, -44, 56, 84, 28, G);
  line("MLMLMLMLMLML", c(0xa8e6bd), 3, -14, -32, -14, -26, 14, -32, 14, -26, 0, -36, 0, -29, -15, 30, -15, 34, 15, 30, 15, 34, 0, 31, 0, 36);
  auto b = .35f+.75f*p.bloom-.25f*p.droop;
  at(0, -46, sway(1.4f, .2f), [&] {
    for (int i = 0; i < 6; i++) at(0, 0, i*TAU/6, [&] { ell(0, -9, 5.5f, 9, c(0xff7fa8)); });
    ell(0, 0, 5, 5, c(0xffd95a));
  }, b);
  face(0, -2, 1, 0x0d3320, {.gap = 12});
}

void stinky() {
  if (mood!=SLEEPY)for (int k : {-1, 0, 1}) line("Mqt", c(0xb9d85a), 2.6f, k*24, k ? -36 : -42, 5, -5, 0, -9, 0, -9);
  auto l = 24+5*p.bloom+5*p.pop-3*p.droop;
  for (int i = 0; i < 5; i++) at(0, 4, i*TAU/5+sway(1.4f, .05f)+(mood == HAPPY ? sinf(t*9)*.16f : 0), [&] {
    auto w = 17-3*p.droop;
    ell(0, -l, w, 16, c(i%2 ? 0xd8443c : 0xe65a48));
    for (auto [x, y, q] : std::initializer_list<Three>{{-7, -6, 3.2f}, {6, -9, 2.6f}, {1, 2, 2.8f}, {9, 2, 2}}) ell(x, -l+y, q, q*.85f, c(0xffd9b8));
  });
  ell(0, 4, 25, 24, c(0xa82a35));
  ell(0, 4, 21, 20, c(0xf7b98c));
  face(0, 3, .86f, 0x4a1210, {.cheek = 0xf0705c, .gap = 10});
}

void mandrake() {
  auto a = -.7f*p.perk-.9f*p.pop+.9f*p.droop+(mood == HAPPY ? sinf(t*12)*.35f : 0);
  auto R = c(0xd9a566);
  for (int k : {-1, 1}) {
    at(k*24, 2, k*a, [&] { line("MQML", R, 6, 0, 0, k*12, 2, k*19, -3, k*13, 0, k*18, 6); });
    line("MQ", R, 9, k*10, 24, k*13, 34, k*17, 41);
  }
  path("MCCCC", R, -26, -14, -30, -36, 30, -36, 26, -14, 24, 0, 32, 10, 26, 22, 18, 36, -18, 36, -26, 22, -32, 10, -24, 0, -26, -14);
  line("MqMqMq", c(0xb07d42), 2.4f, -22, 18, 6, 3, 11, 1, 12, 24, 6, 1, 9, -3, -17, -20, 5, -3, 9, -2);
  for (float q : {-1.f, -.35f, .35f, 1.f}) leaf(0, -28, (q*q>.5f ? 24 : 31)*grow(), 13, q*(.75f+.3f*p.bloom+1.4f*p.droop)+sway(), c(q*q>.5f ? 0x5aa83c : 0x7cc64a));
  face(0, -2, .95f, 0x482806, {.cheek = 0xef8d6b, .gap = 12});
}

void tumbleweed() {
  at(0, 0, mood == SLEEPY || mood == THIRSTY ? 0 : (seed+t*(mood == HAPPY ? 5 : mood == SURPRISED ? 0 : 1.8f)), [&] {
    for (int i = 0; i < 9; i++) at(0, 0, i*.7f, [&] {
      ring(4, 0, 34+5*p.pop-4*p.droop, 17+i*1.8f+4*p.pop, 0, TAU, c(i%3 == 0 ? 0xc99a5b : i%3 == 1 ? 0xe0bd80 : 0xa87a42), 2.8f);
    });
  });
  ell(0, 1, 24, 20, c(0xe9cc96));
  face(0, 0, .9f, 0x4a2f0c, {.cheek = 0xec9166, .gap = 11});
}

void kelp() {
  auto am = (mood == HAPPY ? 13 : mood == SURPRISED ? 3 : mood == SLEEPY ? 4 : 7)*(1-.3f*p.droop);
  auto sp = mood == HAPPY ? 8 : 2.4f;
  auto X = [&](float y) {
    return sinf(t*sp+y*.055f)*am*(y+50)/100+(mood == THIRSTY ? (50-y)*.22f : 0);
  };
  auto q = [&](float y) { return 50-(50-y)*(1-.25f*p.droop+.08f*p.pop); };
  auto half = [&](float y) {
    return 24*sqrtf(fminf(1, (y+47)/26))+sinf(y*.42f+t*3)*3.4f*fminf(1, (y+47)/20)-(y>14 ? (y-14)*.5f : 0);
  };
  gfx::begin();
  for (int y=-46; y<=50; y += 2) y == -46 ? gfx::move(X(y)-half(y), q(y)) : gfx::line(X(y)-half(y), q(y));
  for (int y=50; y>=-46; y -= 2) gfx::line(X(y)+half(y), q(y));
  gfx::close();
  gfx::stroke(c(0x2fa38a), 6);
  gfx::fill(c(0x2fa38a));
  line("MLLL", c(0x74dcc0), 3, X(8), q(8), X(20), q(20), X(32), q(32), X(46), q(46));
  face(X(-20), q(-20), .88f, 0x052f2a, {.cheek = 0xff9f9f, .gap = 11});
}

void frog() {
  auto K = c(0x67c95b);
  ell(-30, 20, 15, 10, c(0x4dac45));
  ell(30, 20, 15, 10, c(0x4dac45));
  for (int k : {-1, 1}) ell(k*20, -22+4*p.droop, 14, 14, K);
  ell(0, 4, 40, 27, K);
  ell(0, 17, 23+4*p.pop, 12+8*p.pop, c(0xd6f5a8));
  ell(-22, 28, 11, 4, c(0x8ee07c));
  ell(22, 28, 11, 4, c(0x8ee07c));
  face(0, -22+4*p.droop, .95f, 0x0f3a12, {.gap = 21, .nomouth = true});
  face(0, -8, 1.25f, 0x0f3a12, {.cheek = 0xff9f7f, .gap = 16, .noeyes = true});
}

void chick() {
  for (int k : {-1, 1}) at(k*29, 2, -k*(.35f*p.perk+1.2f*p.pop-.3f*p.droop+(mood == HAPPY ? .6f+sinf(t*16)*.5f : 0)), [&] { ell(k*4, 8, 7, 14, c(0xffbe2e)); });
  ell(0, -2, 32, 31, c(0xffd84a));
  face(0, -5, 1, 0x4a3205, {.cheek = 0xff9a5c, .nomouth = true});
  beak(6, 0xff8a2b);
  path("MLLLLLLLCC", c(0xfff7e3), -35, 14, -24, 6, -14, 15, -4, 7, 6, 15, 16, 7, 25, 14, 35, 8, 36, 26, 22, 34, 0, 34, -22, 34, -36, 26, -35, 14);
  at(0, -22-24*p.pop+(mood == SLEEPY ? 12 : 4*p.droop)-(mood == HAPPY ? fabsf(sinf(t*8))*7 : 0), .12f+.3f*p.pop+sway(1.5f, .05f), [&] {
    path("MCLLLLLZ", c(0xfff7e3), -26, 2, -24, -24, 24, -24, 26, 2, 16, -4, 8, 4, -1, -4, -10, 4, -18, -3);
  });
}

void penguin() {
  auto K = c(0x4d78b8);
  for (int k : {-1, 1}) at(k*28, -6, -k*(.2f+.3f*p.perk+1.25f*p.pop-.2f*p.droop+(mood == HAPPY ? .6f+sinf(t*16)*.5f : 0)), [&] { ell(k*2, 14, 8, 19, c(0x3c639e)); });
  ell(-13, 38, 11, 4.5f, c(0xffa238));
  ell(13, 38, 11, 4.5f, c(0xffa238));
  box(-32, -42, 64, 79, 31, K);
  path("MCCCC", c(0xf7fbff), 0, -20, -10, -34, -28, -26, -25, -6, -34, 24, -14, 35, 0, 35, 14, 35, 34, 24, 25, -6, 28, -26, 10, -34, 0, -20);
  face(0, -12, .95f, 0x14284a, {.cheek = 0xff9fb0, .gap = 12, .nomouth = true});
  beak(-3, 0xffa238);
  line("MQ", c(0xe8485a), 8, -25, 9, 0, 17, 25, 9);
  at(15, 12, .12f+sway(3, .15f)-.5f*p.pop, [&] { line("ML", c(0xe8485a), 8, 0, 0, 2, 15); });
}

void axolotl() {
  for (int k : {-1, 1})for (float j : {-1.f, 0.f, 1.f}) {
    auto a = j*.5f-.25f*p.perk-.35f*p.pop+.75f*p.droop+sway(2+j*.3f, .12f)+(mood == HAPPY ? sinf(t*11+j)*.2f : 0);
    auto l = 20+7*p.pop;
    at(k*32, -6+j*8, 0, [&] {
      auto x = k*cosf(a)*l;
      auto y = sinf(a)*l;
      line("ML", c(0xe8517f), 5, 0, 0, x, y);
      for (float q : {.45f, .75f, 1.f}) line("MlMl", c(0xff86a8), 2.6f, x*q, y*q, k*2, -7, x*q, y*q, k*3, 6);
    });
  }
  path("MCCQZ", c(0xffa9bf), -16, 14, -22, 34, -8, 34, 0, 34, 16, 34, 30+sway(3, 5), 36, 40+sway(3, 6), 24, 26, 24, 18, 14);
  ell(-14, 31, 7, 4, c(0xff8fac));
  ell(10, 32, 7, 4, c(0xff8fac));
  ell(0, -3, 37, 25, c(0xffbccd));
  face(0, -4, 1, 0x4a1428, {.cheek = 0xff7fa0, .gap = 20});
}

void puffer() {
  auto r = 26+13*p.pop+3*p.bloom-3*p.droop;
  auto F = sinf(t*(mood == HAPPY || mood == SURPRISED ? 20 : 7))*.4f;
  for (int i = 0; i < 18; i++) {
    auto a = i*TAU/18;
    auto l = 3+7*p.pop+2*p.bloom;
    line("ML", c(0xe09b2d), 3.6f, cosf(a)*r, sinf(a)*r, cosf(a)*(r+l), sinf(a)*(r+l));
  }
  for (int k : {-1, 1}) at(k*(r-1), 3, k*F, [&] {
    path("MQQZ", c(0xffb84a), 0, -6, k*18, -14, k*15, 1, k*18, 14, 0, 7);
  });
  ell(0, 0, r, r, c(0xffd257));
  gfx::clip(0, 0, r);
  ell(0, r*.95f, r*1.15f, r*.75f, c(0xfffbe8));
  for (auto [x, y] : std::initializer_list<Two>{{-14, -20}, {2, -24}, {16, -19}}) ell(x, y*r/28, 3.4f, 2.6f, c(0xc9822a));
  gfx::unclip();
  face(0, -1, .9f+.15f*p.pop, 0x4a2c05, {.cheek = 0xff9b6b, .gap = 14});
}

void octopus() {
  auto K = c(mood == HAPPY ? 0xff8a6b : mood == SURPRISED ? 0xffc23d : mood == DIZZY ? 0x7fc4a0 : mood == SLEEPY ? 0x6f74c9 : 0xa773e0);
  auto D = mix(K, 0x000000, .18f);
  for (int i = 0; i < 6; i++) {
    auto x = -25+i*10;
    auto o = (i-2.5f)*(3+5*p.pop+3*p.bloom);
    auto w = sinf(t*(mood == HAPPY ? 10 : 2.6f)+i*1.2f)*5;
    line("MQQ", i%2 ? D : K, 9, x, 14, x+w, 26, x+o*.6f, 34, x+o, 40-10*p.pop, x+o+w+(i<3 ? -6 : 6), 38-14*p.pop-4*p.bloom+3*p.droop);
  }
  path("MCC", K, -34, 4, -40, -52, 40, -52, 34, 4, 32, 24, -32, 24, -34, 4);
  ell(-16, -26, 6, 4, mix(K, 0xffffff, .3f), -.6f);
  face(0, 0, 1, 0x26123d, {.cheek = 0xff9cc0});
}

void jelly() {
  auto u = sinf(t*(mood == HAPPY ? 8 : 2.6f))*.07f;
  for (int i = 0; i < 5; i++) {
    gfx::begin();
    gfx::move(-22+i*11, 8);
    for (int y = 1; y < 7; y++) gfx::line(-22+i*11+sinf(t*(mood == HAPPY ? 9 : 2.4f)+y*.9f+i)*(1.5f+y*(mood == HAPPY ? 1.3f : .6f))+(i-2)*y*p.pop*1.6f, 8+y*(6.4f-1.6f*p.pop-1.2f*p.droop));
    gfx::stroke( c(i%2 ? 0xff9bd6 : 0xa99bff), i%2 ? 5 : 3.4f);
  }
  at(0, 0, 0, [&] {
    gfx::alpha(.25f);
    ell(0, -10, 45, 38, c(0xa99bff));
    gfx::alpha(1);
    path("MCQQQQQQ", c(0xc6b8ff), -37, 6, -42, -52, 42, -52, 37, 6, 30, 14, 24, 7, 18, 14, 12, 7, 6, 14, 0, 7, -6, 14, -12, 7, -18, 14, -24, 7, -30, 14, -37, 6);
    ell(-17, -24, 8, 5, c(0xefe9ff), -.6f);
    face(0, -8, 1, 0x2a1c5c, {.cheek = 0xff9bd6});
  }, 1+u, 1-u);
}

void teacupCrab() {
  auto y = (mood == SLEEPY ? 20 : 7*p.droop)-15*p.pop-(mood == HAPPY ? fabsf(sinf(t*8))*7 : 0);
  auto a = .45f*p.perk-.1f*p.pop-.8f*p.droop;
  auto o = mood == HAPPY ? .25f+fabsf(sinf(t*11))*.45f : .3f+.35f*p.pop;
  for (int k : {-1, 1}) at(k*(24+7*p.pop), -8+y*.7f, k*(.95f-a), [&] {
    line("ML", c(0xe8603f), 7, 0, 6, 0, -14);
    at(0, -20, 0, [&] {
      at(0, 4, -o*.5f, [&] {
        path("MCQZ", c(0xff7a55), 0, 4, -14, 0, -13, -16, -5, -20, -3, -8, 1, 2);
      });
      at(0, 4, o*.5f, [&] {
        path("MCQZ", c(0xff7a55), 0, 4, 14, 0, 13, -16, 5, -20, 3, -8, -1, 2);
      });
    });
  });
  ell(0, -10+y, 26, 22, c(0xff7a55));
  face(0, -14+y, .9f, 0x4a1206, {.cheek = 0xffc09a, .gap = 12});
  ring(33, 12, 10, 10, -1.4f, 1.6f, c(0xdfeaf5), 6);
  path("MLCC", c(0xf6fbff), -35, -4, 35, -4, 35, 22, 22, 34, 0, 34, -22, 34, -35, 22, -35, -4);
  line("MQ", c(0x6ba6dc), 4, -33, 5, 0, 12, 33, 5);
  for (float x : {-16.f, 0.f, 16.f}) ell(x, 18-fabsf(x)*.06f, 3.4f, 3.4f, c(0xff9dbb));
  ell(0, 35, 20, 3.6f, c(0xdfeaf5));
}

void noodle() {
  auto A = c(0x35b0a7);
  auto Q = c(0xffe08a);
  auto h = -17-17*p.pop-7*p.bloom+13*p.droop+(mood == HAPPY ? sinf(t*9)*3 : 0);
  auto x = (mood == HAPPY ? sinf(t*9)*7 : sway(1.8f, 3))+6*p.droop;
  line("MQ", A, 8, 34, 28, 52, 30, 50+sway(4, 3), 16-8*p.perk);
  for (auto [y, w] : std::initializer_list<Two>{{26, 40}, {12, 31}}) {
    box(-w, y-9, w*2, 18, 9, A);
    for (int i = -2; i < 3; i++) line("Ml", Q, 5, i*w*.38f-2, y-5, 4, 10);
  }
  line("MQ", A, 21, 0, 8, -x, h*.4f, x, h);
  ell(x, h, 30, 20, A);
  face(x, h-2, .95f, 0x06302d, {.cheek = 0xff9f86, .gap = 16});
  if (mood == HAPPY || (mood == CONTENT && fmodf(t, 3)<.45f)) line("Mlmlml", 0xff7f9c, 2.4f, x, h+12, 0, 7, 0, 0, -3, 4, 3, -4, 3, 4);
  at(x+sway(1.5f, 1), h-15, .12f+sway(1.5f, .05f), [&] {
    path("MCZ", c(0xf2607d), -17, 0, -16, -22, 16, -22, 17, 0);
    line("ML", c(0xfff1e0), 7, -16, 0, 16, 0);
    ell(0, -19-3*p.pop, 5.5f, 5.5f, c(0xfff1e0));
  });
}

void moth() {
  auto z = mood == SLEEPY;
  auto f = z ? .32f : (mood == HAPPY ? .72f+sinf(t*20)*.28f : mood == SURPRISED ? 1.1f : .82f+sinf(t*6)*.16f-.3f*p.droop);
  auto wing = [&] {
    for (int k : {-1, 1}) at(k*10, -2, k*(.35f*p.droop), [&] {
      path("MCCZ", c(0xc9a27a), 0, 0, k*14, -40, k*52, -44, k*54, -18, k*52, 4, k*22, 8, 0, 6);
      path("MCCZ", c(0xe0c39c), 0, 4, k*24, 2, k*44, 14, k*32, 30, k*18, 38, k*4, 20, 0, 8);
      ell(k*37, -18, 8, 8, c(0x7a4f6b));
      ell(k*37, -18, 4, 4, c(0xffd98a));
      ell(k*24, 19, 4.5f, 4.5f, c(0x7a4f6b));
    }, f, 1);
  };
  if (!z) wing();
  for (int k : {-1, 1}) at(k*8, -24, k*(.5f-.25f*p.pop+.9f*p.droop)+flick(k), [&] {
    line("ML", c(0xf3dfc0), 2.6f, 0, 0, 0, -20);
    for (int i = 1; i < 5; i++) line("MlMl", c(0xf3dfc0), 2, 0, -i*4.6f, -6, -4, 0, -i*4.6f, 6, -4);
  });
  for (int i = 0; i < 14; i++) { auto a = i*TAU/14; ell(cosf(a)*20, 4+sinf(a)*25, 7, 7, c(0xf7e8cf)); }
  ell(0, 4, 22, 26, c(0xf7e8cf));
  if (z) at(0, 16, 0, [&] {
    for (int k : {-1, 1}) path("MCC", c(k>0 ? 0xc9a27a : 0xb8906a), k*30, -10, k*30, 16, k*8, 24, 0, 22, k*-2, 10, k*8, -2, k*30, -10);
  });
  face(0, -3, .9f, 0x3f2636, {.cheek = 0xffa58c, .gap = 11});
}

void rolyPoly() {
  auto z = mood == SLEEPY;
  if (!z) {
    for (int i = 0; i < 6; i++) {
      auto x = -30+i*12;
      line("ML", c(0x4f618c), 4.4f, x, 18, x+sinf(t*(mood == HAPPY ? 20 : 7)+i*1.4f)*4, 29);
    }
    for (int k : {-1, 1}) line("MQ", c(0x8ea3d1), 3.6f, k*9, -20, k*14, -36-7*p.pop+12*p.droop, k*(25-6*p.pop), -38-8*p.pop+22*p.droop+sway(3, 3));
  }
  auto shell = c(0x6d82b5);
  auto edge = c(0x8ea3d1);
  if (z) {
    ell(0, 0, 31, 30, shell);
    for (int i = 0; i < 5; i++) {ring(0, 0, 29-i*.1f, 29-i*.1f, -2.9f+i*.55f, -2.55f+i*.55f, edge, 4); } line("MQ", edge, 3, -27, 12, 0, 26, 27, 12);
  } else {
    path("MCQ", shell, -46, 20, -46, -36, 46, -36, 46, 20, 0, 28, -46, 20);
    for (float x : {-32.f, -22.f, 22.f, 32.f}) line("MQ", edge, 3.4f, x, -10+fabsf(x)*.12f, x*1.25f, 4, x*1.18f, 20);
  }
  ell(0, 3, 22, 19, c(0xc3d0ee));
  face(0, 1, .88f, 0x1b2748, {.cheek = 0xff9fb0, .gap = 10.5f});
}

void slowpoke() {
  auto sw = (mood == HAPPY ? sinf(t*5)*.16f : sway(1.2f, .06f));
  auto K = c(0xb08d6c);
  auto D = c(0x8a6a4e);
  at(0, -60, sw, [&] {
    line("MLML", c(0x5f9f45), 3.4f, -15, -130, -15, 28, 15, -130, 15, 28);
    leaf(-15, -20, 15, 9, -1.1f, c(0x7cc64a));
    leaf(15, -4, 15, 9, 1.1f, c(0x7cc64a));
    at(0, 60+5*p.droop-8*p.pop, 0, [&] {
      for (int k : {-1, 1}) {
        line("MQ", D, 11, k*24, 2, k*31, -22, k*15, -37+4*p.pop-5*p.droop);
        for (float q : {-3.f, 1.f, 5.f}) line("Ml", c(0xf3e6cf), 2.4f, k*15+k*q-k*3, -39-5*p.droop, -k*3, -5);
        ell(k*13, 33, 9, 6, D);
      }
      box(-29, -27, 58, 62, 28, K);
      ell(0, 22, 17, 11, c(0xcbab8a));
      ell(0, -5, 24, 19, c(0xf3e2c8));
      for (int k : {-1, 1}) at(k*14, -6, k*.35f, [&] { ell(k*2, 1, 9.5f, 7, c(0x94714f)); });
      line("MqMq", c(0x7cc64a), 3, -9, -26, 3, -7, 8, -5, 2, -28, 5, -5, 9, 0);
      face(0, -5, .9f, 0x2a1708, {.cheek = 0xff9a80, .gap = 12.5f});
      nose(1, 0x3a2212, 4.2f);
    });
  });
}

void puddle() {
  auto G1 = c(0x5fc49a);
  auto G2 = c(0x3f9f7c);
  auto y = -8-7*p.pop-5*p.perk+(mood == SLEEPY ? 22 : 11*p.droop)+(mood == HAPPY ? sinf(t*8)*5 : 0);
  auto x = 16+(mood == HAPPY ? sinf(t*4)*5 : sway(1.6f, 2));
  auto w = mood == SLEEPY ? 5 : 0;
  at(0, 0, 0, [&] {
    ell(-22, 20+w+sway(2, 1.5f), 14, 17, G1);
    path("MLLZ", G2, -31, 7+w, -24, -4+w, -17, 4+w);
    line("MQ", G1, 7, -46, 26, -54, 18+w, -50, 8+w);
    path("MCLCZ", G1, 4, 30, 4, 12, x-13, 14, x-12, y, x+12, y, x+13, 14, 30, 14, 32, 30);
  });
  for (int k : {-1, 1}) {
    line("ML", G2, 4, x+k*8, y-13, x+k*11, y-23+4*p.droop);
    ell(x+k*11, y-24+4*p.droop, 3.6f, 3.6f, c(0xffd95a));
    at(x+k*23, y-3, k*(.2f+.6f*p.droop)+flick(k), [&] { path("MLLLLZ", G2, 0, -5, k*13, -9, k*10, 0, k*13, 7, 0, 5); });
  }
  ell(x, y, 26, 18, G1);
  face(x, y-3, .9f, 0x0a3324, {.cheek = 0xff9f94, .gap = 14});
  path("MQTTTQC", c(0x3f8fd0, 0x6f7f86), -56, 28, -50, 20+sinf(t*3), -36, 24, -8, 24, 20, 24, 44, 23, 56, 24, 56, 29, 50, 36, -50, 36, -56, 28);
  line("MqMq", c(0x8fd0f5, 0x93a0a4), 2.6f, -38, 29, 8, -3, 16, 0, 4, 30, 8, -3, 16, 0);
}

void urchin() {
  for (int i = 0; i < 30; i++) {
    auto a = i*TAU/30;
    auto l = 11+(i%2)*6+7*p.pop+4*p.bloom-5*p.droop;
    auto q = a+sinf(t*(mood == HAPPY ? 10 : 2)+i*.9f)*.09f;
    line("ML", c(i%2 ? 0x7a55c4 : 0xa07be8), 4.4f, cosf(a)*24, 3+sinf(a)*24, cosf(q)*(25+l), 3+sinf(q)*(25+l));
  }
  ell(0, 3, 27, 26, c(0x6a48b0));
  ell(0, 5, 21, 19, c(0xc6aef5));
  face(0, 4, .86f, 0x22104a, {.cheek = 0xff94c0, .gap = 10});
  at(3+sway(1.5f, 1), -21-23*p.pop+(mood == SLEEPY ? 6 : 4*p.droop)-(mood == HAPPY ? fabsf(sinf(t*8))*6 : 0), .14f+.3f*p.pop+sway(1.5f, .05f), [&] {
    box(-13, -23, 26, 24, 3, c(0x5a6478));
    line("ML", c(0x5a6478), 5, -20, 1, 20, 1);
    line("ML", c(0xf2607d), 5, -12, -5, 12, -5);
  });
}

void pomPom() {
  auto pom = [&](float x, float y, float r, uint32_t f) {
    for (int i = 0; i < 13; i++) {
      auto a = i*TAU/13+x;
      ell(x+cosf(a)*r*.84f, y+sinf(a)*r*.84f, r*.3f, r*.3f, f);
    }
    ell(x, y, r*.95f, r*.95f, f);
    ell(x-r*.25f, y-r*.35f, r*.3f, r*.22f, mix(f, 0xffffff, .45f));
  };
  const uint32_t beads[] = {0xff9f5a, 0xffd95a, 0x8fdc7a, 0x74c8f2};
  for (int i = 0; i < 4; i++) {
    auto y = 16-(mood == HAPPY ? fmaxf(0, sinf(t*8-i*.9f))*18 : mood == SURPRISED ? p.pop*(8+i*3) : sinf(t*2.6f+i)*2.5f*(1-p.droop));
    line("ML", c(0x7a5a8a), 4, -46+i*16, y+10, -46+i*16, 28);
    pom(-46+i*16, y, 12.5f, c(beads[i]));
  }
  auto y = -1-12*p.pop+9*p.droop+(mood == HAPPY ? sinf(t*8)*4 : 0);
  for (int k : {-1, 1}) {
    auto a = k*(.4f+.9f*p.droop-.1f*p.pop)+sway(2, .1f);
    line("ML", c(0x7a5a8a), 3, 22+k*7, y-16, 22+k*7+sinf(a)*17, y-16-cosf(a)*17);
    pom(22+k*7+sinf(a)*18, y-16-cosf(a)*18, 5, c(k>0 ? 0xffd95a : 0x74c8f2));
  }
  pom(22, y+2, 24, c(0xff9fc6));
  face(23, y+1, .9f, 0x5a1a3c, {.cheek = 0xff6f9f, .gap = 11.5f});
}

void tubs() {
  auto y = (mood == SLEEPY ? 15 : 5*p.droop-9*(1-p.pop))-14*p.pop-(mood == HAPPY ? fabsf(sinf(t*7))*6 : 0);
  auto sp = mood == HAPPY ? .8f+sinf(t*12)*.2f : p.pop;
  at(34, -6+y*.4f, .25f+sway(3, .15f)+.5f*p.droop, [&] {
    path("MQQQQQQZ", c(0x4f8fd0), -5, 14, -3, 0, 0, -8, -14, -10, -15, -20, -3, -20, 2, -12, 6, -21, 18, -20, 16, -8, 5, -7, 5, 6, 4, 14);
  });
  if (sp>.05f)for (float k : {-1.f, -.4f, .4f, 1.f}) line("MQT", 0x9fdcff, 3.4f, 0, -28+y, k*4, -44*sp-6+y, k*15, -42*sp-2+y, k*22, -28+y-8*sp);
  ell(-3, -6+y, 32, 25, c(0x69abe8));
  face(-3, -9+y, .95f, 0x0d2a4a, {.cheek = 0xff9fb8, .gap = 15});
  for (auto [x, r] : std::initializer_list<Two>{{-34, 8}, {-22, 6}, {22, 7}, {33, 9}, {12, 5}}) ell(x, sinf(t*2+x), r, r*.9f, 0xffffff);
  for (int k : {-1, 1}) ell(k*25, 34, 6, 5, c(0xe6b84c));
  path("MLCLC", c(0xf7fbff), -44, 2, 44, 2, 43, 26, 34, 34, 20, 34, -20, 34, -34, 34, -43, 26, -44, 2);
  path("MCLCQ", c(0xdbe7f2), -41, 14, -37, 28, -30, 34, -20, 34, 20, 34, 30, 34, 37, 28, 41, 14, 0, 24, -41, 14);
  line("ML", c(0xffffff), 7, -46, 3, 46, 3);
}

void walkies() {
  auto st = sinf(t*(mood == HAPPY ? 14 : 5))*(mood == SLEEPY || mood == THIRSTY ? 0 : 3);
  for (int k : {-1, 1}) {
    line("ML", c(0xf3c79a), 5, k*12, 20, k*13, 33+st*k*.6f);
    path("MLQLZ", c(0xf2607d), k*13-7, 31+st*k*.6f, k*13+4, 31+st*k*.6f, k*13+12, 36+st*k*.6f, k*13+11, 41+st*k*.6f, k*13-7, 41+st*k*.6f);
  }
  ell(0, -8, 34, 34, 0x1d3a52);
  gfx::clip(0, -8, 34);
  auto lv = -22+26*p.droop*p.fade;
  gfx::begin();
  gfx::move(-40, 40);
  for (int x=-40; x<=40; x += 5) gfx::line(x, lv+sinf(x*.12f+t*(mood == HAPPY ? 9 : 3))*(1.5f+3*p.pop+(mood == HAPPY ? 2 : 0)));
  gfx::line(40, 40);
  gfx::fill(c(0x4aa8e0, 0x7f9aa0));
  ell(-14, 22, 8, 6, c(0x7f6bc4));
  ell(4, 24, 10, 6, c(0x5b8f5a));
  gfx::unclip();
  at(-3, -4-26*p.pop+8*p.droop+sinf(t*2.4f)*2, -.25f*p.pop+(mood == HAPPY ? sinf(t*8)*.18f : 0), [&] {
    at(15, 0, sinf(t*(mood == HAPPY ? 16 : 6))*.3f, [&] {
      path("MQQQ", c(0xffb14a), -2, 0, 8, -16, 15, -12, 12, 0, 15, 12, 8, 14, -2, 0);
    });
    path("MQZ", c(0xffb14a), -6, -14, 2, -25, 10, -13);
    ell(0, 0, 22, 17, c(0xff8a2e));
    face(-3, 0, .76f, 0x4a1c05, {.cheek = 0xffd08a, .gap = 11});
  }, .84f);
  ring(0, -8, 34, 34, -1.02f, PI+1.02f, c(0xd8f0ff), 3);
  line("ML", c(0xeaf8ff), 5, -19, -37, 19, -37);
  line("MQ", c(0xeaf8ff), 3, -26, -18, -29, -8, -26, 2);
}

void seal() {
  auto K = c(0xa3b8cf);
  auto D = c(0x7f98b4);
  auto cl = mood == HAPPY ? sinf(t*14)*.4f : 0;
  at(36, 26, .35f-.5f*p.perk-.4f*p.pop+cl*.5f, [&] { ell(10, -4, 13, 5.5f, D, -.5f); ell(12, 4, 13, 5.5f, D, .15f); });
  path("MCCQ", K, -37, 33, -47, 6, -32, -33, 0, -33, 32, -33, 47, 6, 37, 33, 0, 38, -37, 33);
  ell(0, 25, 23, 10, c(0xc9d7e5));
  for (auto [x, y] : std::initializer_list<Two>{{-22, -15}, {-14, -23}, {24, -12}, {17, -21}, {30, 2}}) ell(x, y, 2.6f, 2.2f, D);
  at(0, -1, 0, [&] { sealFace(c(0xdce6ef)); });
  for (int k : {-1, 1}) at(k*30, 16, -k*(.15f+1*p.pop+(mood == HAPPY ? .6f : 0)-.1f*p.droop)-k*cl, [&] { ell(k*6, 10, 7, 15, D, -k*.35f); });
}

void manatee() {
  auto K = c(0x93a5ae);
  auto D = c(0x748891);
  auto w = mood == HAPPY ? sinf(t*8) : sinf(t*2)*.5f;
  path("MCLCZ", K, 20, -18, 40, -14, 46, -2, 50, 2+w*5, 50, 12+w*5, 40, 14, 32, 20, 18, 24);
  ell(56, 6+w*7-8*p.perk+6*p.droop, 10, 15, D, .5f-w*.25f);
  ell(0, 2, 43, 28, K);
  line("MQMQ", D, 2.6f, 29, -13, 34, 0, 30, 15, 37, -7, 40, 2, 37, 10);
  for (int k : {-1, 1}) at(k*29-3, 20, -k*(.15f+.9f*p.pop+(mood == HAPPY ? .5f+sinf(t*9)*.4f : 0)), [&] { ell(k*3, 6, 7.5f, 13, D, -k*.3f); });
  at(-5, 0, 0, [&] { manaFace(c(0xb4c2c9)); });
}

void stingray() {
  auto f = flap();
  auto K = c(0x6c8fcb);
  line("MQT", c(0x4f70aa), 4.5f, 0, 24, sway(3, 10), 36, sway(2.4f, 14), 44, sway(2, 20), 56);
  ray(f, 52, 30, K);
  ray(f*.6f, 35, 24, c(0x86a7dd));
  for (auto [x, y] : std::initializer_list<Two>{{-33, 0}, {33, 0}, {-27, -8}, {27, -8}, {-40, 3}, {40, 3}}) ell(x, y+f*.55f, 2.6f, 2.2f, c(0xc4d8f7));
  for (int k : {-1, 1}) line("Mq", c(0x4f70aa), 2, k*9, 19, k*4, 1, k*7, -2);
  face(0, -3, 1, 0x13264a, {.cheek = 0xff9fb8, .gap = 14});
}

void floatie() {
  auto b = sinf(t*(mood == HAPPY ? 7 : 2.4f))*2;
  auto y = (mood == SLEEPY ? 11 : 6*p.droop)-9*p.pop;
  auto Y = c(0xffd23d);
  auto band = [&](float from, float to, uint32_t rgb, float w) { ring(2, 17+b, 37, 10, from, to, rgb, w, true); };
  band(PI, TAU, c(0xe0ab1c), 14);
  at(3, -3+y+b, sway(1.4f, .04f), [&] { hippoHead(c(0x7fa6b8), c(0xa1c3d1), 0x172f3b); }, .8f);
  band(-.05f, PI+.05f, Y, 16);
  for (float a : {.5f, 1.35f, 2.2f}) band(a, a+.3f, c(0xfff6d6), 16);
  at(-42, 4+b-4*p.pop+5*p.droop, sway(2.2f, .08f)-.15f*p.perk, [&] {
    line("ML", Y, 13, 2, 12, 1, 2);
    ell(0, -5, 12, 11, Y);
    path("MQQZ", c(0xff8a2b), -9, -6, -20, -7, -20, -2, -15, 2, -8, 0);
    ell(-4, -8, 2, 2.6f, 0x3a2a08);
  });
  path("MQTTTQQT", c(0x4aa8e0, 0x7f9aa0), -56, 30, -46, 25+b, -34, 29, -10, 29, 14, 29, 38, 29, 50, 26, 56, 31, 40, 38, 0, 38, -56, 30);
  line("MqMq", c(0xa5dcfa), 2.4f, -34, 33, 8, -2, 14, 0, 8, 33, 8, -2, 14, 0);
}

void justAFace() { face(0, -6, 2, c(0x85b7eb), {.gap = 13, .flat = true}); }

void snapper() {
  auto o = mood == HAPPY ? 3+fabsf(sinf(t*8))*13 : mood == SLEEPY ? 0 : mood == THIRSTY ? 7 : 4+3*sinf(t*2)+5*p.pop;
  line("ML", c(0x4ea348), 7, 0, 18, 0, 42);
  for (int k : {-1, 1}) leaf(0, 43, 29, 13, lang(k, 1.15f), c(0x6dc158));
  at(0, -4, p.droop*.22f+sway(1.4f, .05f), [&] {
    ell(0, 2, 37, 8+o, c(0xe23d6d));
    path("MQCZ", c(0x7ed462), -42, 2+o, 0, 12+o, 42, 2+o, 38, 32+o, -38, 32+o, -42, 2+o);
    path("MQCZ", c(0x8fe070), -42, -o, 0, 8-o, 42, -o, 40, -48-o, -40, -48-o, -42, -o);
    for (int i = 0; i < 6; i++) {
      auto x = -30+i*12.f;
      auto b = (1-x*x/1764)*5;
      path("MLLZ", 0xfffbe6, x-4, -o+b-1, x+4, -o+b-1, x, -o+b+9);
      if (i < 5) path("MLLZ", 0xfffbe6, x+2, 3+o+b, x+10, 3+o+b, x+6, o+b-6);
    }
    face(0, -18-o, .95f, 0x123c14, {.nomouth = true});
  });
}

void radish() {
  auto w = sinf(t*(mood == HAPPY ? 16 : 3))*(mood == HAPPY ? 13 : 4);
  line("MQ", c(0xffe3ee), 5, 0, 22, 0, 36, w, 46);
  path("MCCC", c(0xf4508a), -36, -4, -36, -36, 36, -36, 36, -4, 36, 18, 12, 24, 0, 38, -12, 24, -36, 18, -36, -4);
  // The pale tip follows the body's edge, with a rounded top
  gfx::begin();
  gfx::move(15.78f, 24.99f);
  gfx::cubic(10.08f, 29.03f, 4.28f, 33.01f, 0, 38);
  gfx::cubic(-4.28f, 33.01f, -10.08f, 29.03f, -15.78f, 24.99f);
  for (int i = 1; i < 12; i++) { float a = PI+1.017f+i*(PI-2.034f)/12; gfx::line(cosf(a)*30, 42+sinf(a)*20); }
  gfx::fill(c(0xffe3ee));
  for (int i = 0; i < 3; i++) {
    auto a = (i-1)*.75f;
    leaf(0, -24, (i == 1 ? 38 : 32)*grow(), 17, a*(.8f+.35f*p.bloom+2*p.droop)+(i == 1 ? p.droop*.9f : 0)+(mood == HAPPY ? sinf(t*12+i)*.18f : 0)+sway(2+i*.3f, .1f), c(i == 1 ? 0x7fd067 : 0x57b84f));
  }
  face(0, -6, 1, 0x4a0a26, {.cheek = 0xffb0cb});
}

void narwhal() {
  at(36, 14, -.3f+sway(3, .2f)+.5f*p.droop+(mood == HAPPY ? sinf(t*12)*.3f : 0), [&] {
    path("MQQQQQQZ", c(0x5c9fd0), -8, 8, 6, 2, 8, -8, 0, -22, -4, -20, 6, -20, 11, -10, 18, -20, 27, -17, 20, -6, 13, -4, 10, 14, -8, 14);
  });
  at(0, -24, .1f+p.droop*.35f, [&] {
    path("MLLZ", c(0xffeec4), -6, 4, 0, -36, 6, 4);
    line("MLMLML", c(0xe0b866), 2.4f, -5, -3, 4, -7, -4, -12, 3, -16, -2, -21, 2, -24);
    auto y = -11-25*p.pop-(mood == HAPPY ? fabsf(sinf(t*6))*13 : 0);
    at(0, y, mood == HAPPY ? sinf(t*6)*.5f : 0, [&] { ring(0, 0, 10, 5, 0, TAU, c(0xff86b3), 6); });
    for (int q : {-9, -2, 6}) ell(q, y+(q == -2 ? 5 : 2), 1.2f, 1.2f, 0xffffff);
  });
  path("MCCC", c(0x74b6e3), 0, -28, 32, -28, 44, 0, 38, 16, 28, 38, -28, 38, -36, 16, -42, 0, -32, -28, 0, -28);
  path("MQC", c(0xe6f5ff), -35, 14, 0, 24, 37, 14, 28, 38, -28, 38, -35, 14);
  ell(-34, 14, 8, 5, c(0x5c9fd0), -.6f);
  face(0, 0, 1, 0x0f2f4a, {.cheek = 0xff9db5});
}

void capybara() {
  const uint32_t ink = 0x2f190a;
  for (int k : {-1, 1}) ell(k*27, -22, 8, 8+2*p.pop, c(0x8f5f36));
  box(-36, -24, 72, 60, 24, c(0xb9824f));
  box(-19, 2, 38, 25, 12, c(0xa06d3e));
  face(0, -6, .95f, ink, {.cheek = 0xef8a63, .gap = 23, .nomouth = true});
  for (int k : {-1, 1}) ell(k*6, 8, 2.4f, 3, ink);
  face(0, 7, .8f, ink, {.noeyes = true});
  for (int k : {-1, 1}) ell(k*15, 35, 10, 4, c(0x8f5f36));
  at(sway(1.5f, 2)+(mood == HAPPY ? sinf(t*7)*6 : 0), -35-24*p.pop+(mood == SLEEPY ? 2 : 0), sway(1.5f, .1f)+p.droop*.3f, [&] {
    ell(0, 0, 13, 12.5f, c(0xff9d2e));
    ell(-4, -4, 3, 2, c(0xffc982));
    leaf(1, -11, 13, 8, 1+sway(), c(0x6fbb3c));
  });
}

void lantern() {
  auto b = .25f+.75f*p.bloom-.2f*p.droop;
  auto x = 30+sway(2, 4);
  auto y = -40+22*p.droop-5*p.pop+(mood == HAPPY ? sinf(t*9)*4 : 0);
  line("MQ", c(0x4a7f94), 3.6f, 2, -26, 6, -52, x, y);
  gfx::alpha(.35f*b);
  ell(x, y, 20, 20, 0xfff3a0);
  gfx::alpha(1);
  ell(x, y, 7, 7, mix(0x6b6a4a, 0xfff3a0, b+.15f));
  at(-34, 2, sway(5, .3f), [&] { path("MLQZ", c(0x356b80), 6, 0, -16, -15, -10, 0, -16, 15); });
  at(34, 8, sinf(t*8)*.3f, [&] { path("MQQZ", c(0x356b80), -4, -5, 14, -10, 13, 3, 10, 12, -4, 7); });
  path("MCCC", c(0x4a8ea8), 0, -29, 34, -29, 42, 2, 34, 16, 24, 36, -24, 36, -34, 16, -42, 2, -34, -29, 0, -29);
  face(0, -5, 1, 0x0a2530, {.cheek = 0xff9a94, .nomouth = true});
  auto o = glad() ? 7 : 0;
  path("MQQQ", 0x12303c, -18, 10, 0, 15, 18, 10, 12, 22+o, 0, 22+o, -12, 22+o, -18, 10);
  for (int q : {-11, -1, 9}) path("MLLZ", 0xfdfbe8, q-3, 20+o*.7f, q+4, 20+o*.7f, q+.5f, 12+o*.3f);
}
}  // namespace

const Character characters[CHARACTERS] = {
  {"Pea trio", BOUNCE, 30, true, DOT, 0xa5e35c, 3, peaTrio},
  {"Seedling", HOP, 32, false, LEAF, 0x8fd14f, 1, seedling},
  {"Dandelion", FLOAT, 46, false, SEED, 0xffffff, 15, dandelion},
  {"Cactus", HOP, 40, false, PETAL, 0xff7fa8, 5, cactus},
  {"Stinky", HOP, 40, false, PETAL, 0xd8443c, 4, stinky},
  {"Mandrake", HOP, 42, false, LEAF, 0x7cc64a, 2, mandrake},
  {"Tumbleweed", BOUNCE, 38, false, DOT, 0xd8b276, 6, tumbleweed},
  {"Kelp", FLOAT, 50, false, DOT, 0xa6e6ff, 5, kelp},
  {"Frog", HOP, 30, false, DOT, 0xa6e6ff, 5, frog},
  {"Chick", HOP, 34, false, PETAL, 0xfff7e3, 3, chick},
  {"Penguin", HOP, 40, false, DOT, 0xffffff, 8, penguin},
  {"Axolotl", FLOAT, 34, false, DOT, 0xa6e6ff, 5, axolotl},
  {"Puffer", FLOAT, 36, false, DOT, 0xa6e6ff, 6, puffer},
  {"Octopus", FLOAT, 42, false, DOT, 0x4d4a75, 7, octopus},
  {"Jelly", FLOAT, 48, false, DOT, 0xc9b8ff, 6, jelly},
  {"Teacup crab", HOP, 36, false, HEART, 0xff8fb0, 2, teacupCrab},
  {"Noodle", HOP, 36, false, DOT, 0xffd54d, 4, noodle},
  {"Moth", FLOAT, 38, true, DOT, 0xffe9b0, 7, moth},
  {"Roly-poly", BOUNCE, 30, false, DOT, 0xa9bbe0, 5, rolyPoly},
  {"Slowpoke", FLOAT, 38, false, LEAF, 0x7cc64a, 2, slowpoke},
  {"Puddle", HOP, 32, true, DOT, 0x8fd6ff, 9, puddle},
  {"Urchin", BOUNCE, 36, false, DOT, 0xa6e6ff, 5, urchin},
  {"Pom-pom", HOP, 30, true, DOT, 0xff9fc6, 5, pomPom},
  {"Tubs", HOP, 38, true, DOT, 0xc9f0ff, 9, tubs},
  {"Walkies", HOP, 42, false, DOT, 0x8fd6ff, 7, walkies},
  {"Seal", HOP, 34, true, DOT, 0xa6e6ff, 5, seal},
  {"Manatee", FLOAT, 32, true, DOT, 0xa6e6ff, 6, manatee},
  {"Stingray", FLOAT, 52, true, DOT, 0xa6e6ff, 6, stingray},
  {"Floatie", HOP, 36, true, DOT, 0x8fd6ff, 8, floatie},
  {"Just a face", BOUNCE, 32, false, HEART, 0xed93b1, 3, justAFace},
  {"Snapper", HOP, 44, false, HEART, 0xff8fb0, 2, snapper},
  {"Radish", BOUNCE, 44, false, LEAF, 0x57b84f, 1, radish},
  {"Narwhal", FLOAT, 34, false, HEART, 0xff8fb0, 2, narwhal},
  {"Capybara", HOP, 36, false, LEAF, 0x6fbb3c, 1, capybara},
  {"Lantern", FLOAT, 36, false, DOT, 0xfff3a0, 7, lantern},
};

void drawCharacter(int which, Mood m, const Pose& pose, float time) {
  p = pose; mood = m; t = time; seed = which * 1.3f;
  characters[which].draw();
}

void drawBit(Bit bit, uint32_t rgb, float x, float y, float turn, float fade) {
  gfx::alpha(fade);
  if (bit == LEAF) leaf(x, y, 20, 12, turn, rgb);
  if (bit == PETAL) ell(x, y, 5, 11, rgb, turn);
  if (bit == DOT) ell(x, y, 3.5f, 3.5f, rgb);
  if (bit == SEED) at(x, y, turn * .2f, [&] { line("ML", rgb, 1.4f, 0, 0, 0, 9); ell(0, -1, 4, 3, rgb); });
  if (bit == HEART) at(x, y, 0, [&] { path("MCC", rgb, 0, 7, -14, -2, -8, -11, 0, -4, 8, -11, 14, -2, 0, 7); });
  gfx::alpha(1);
}
