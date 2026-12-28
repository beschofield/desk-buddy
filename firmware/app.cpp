// Starter firmware: two buddies, enough to prove the screen, touch, motion and storage.
// Tap for a hello, press and hold for rain, swipe to switch, shake to make them dizzy.
#include "board.h"
#include "gfx.h"
#include <cmath>
#include <cstdlib>

namespace {
enum Mood { CONTENT, HAPPY, SURPRISED, DIZZY, SLEEPY };
struct Pose { float perk, bloom, pop, droop; };
const Pose POSES[] = {{.35f, .35f, 0, 0}, {1, 1, 0, 0}, {1, 1, 1, 0}, {.2f, .3f, 0, .25f}, {0, 0, 0, .55f}};

struct Buddy {
  Mood mood; Pose p;
  float t, x, y, vx, hop, wait, left, idle, squash, bounce, look;
};
struct Drop { float x, y, end; bool on; };

uint16_t frame[SCREEN_W * SCREEN_H];
Buddy buddies[2];
Drop drops[24];
const int COUNT = 2;
const float FOOT[COUNT] = {32, 30};
int current, other;
uint32_t last;

// touch
bool touching, sliding, raining;
int startX, startY, lastX;
uint32_t touchedAt;
// sliding between buddies
float offset, goal, cloud;
int side;  // 1 brings the next buddy in from the right, -1 from the left, 0 none
bool settling;

Buddy* b;  // the one being drawn

float chance() { return (board_random() & 0xffff) / 65536.f; }
float sway(float speed, float amount) { return sinf(b->t * speed) * amount; }
bool glad() { return b->mood == HAPPY || b->mood == SURPRISED; }
void at(float x, float y, float r = 0, float sx = 1, float sy = 1) { gfx::save(); gfx::translate(x, y); gfx::rotate(r); gfx::scale(sx, sy); }

void curve(float x, float y, float cx, float cy, float x2, float y2, uint32_t ink, float w) {
  gfx::begin(); gfx::move(x, y); gfx::quad(cx, cy, x2, y2); gfx::stroke(ink, w);
}

void face(float x, float y, float s, uint32_t ink, float gap, uint32_t cheek, bool eyes, bool mouth) {
  at(x, y, 0, s, s);
  if (cheek) {
    gfx::alpha(glad() ? 1 : .55f);
    for (int k = -1; k <= 1; k += 2) gfx::ellipse(k * (gap + 10), 9, 5.5f, 3.6f, cheek);
    gfx::alpha(1);
  }
  if (eyes) for (int k = -1; k <= 1; k += 2) {
    float e = k * gap;
    if (glad()) curve(e - 6, 2, e, -9, e + 6, 2, ink, 3.8f);
    else if (b->mood == SLEEPY) curve(e - 6, -1, e, 5, e + 6, -1, ink, 3.4f);
    else if (b->mood == DIZZY) {
      at(e, -1, b->t * 5 * k);
      gfx::begin(); gfx::move(0, 0);
      for (int i = 1; i < 15; i++) gfx::line(cosf(i * .75f) * i * .56f, sinf(i * .75f) * i * .56f);
      gfx::stroke(ink, 2.4f); gfx::restore();
    } else if (fmodf(b->t, 3.6f) < .13f) curve(e - 5, 0, e, 0, e + 5, 0, ink, 3.4f);
    else { gfx::ellipse(e + b->look, -1, 5.2f, 7.4f, ink); gfx::ellipse(e + b->look + 1.7f, -4, 1.9f, 1.9f, 0xffffff); }
  }
  if (mouth) {
    if (glad()) { gfx::begin(); gfx::move(-8, 8); gfx::quad(0, 23, 8, 8); gfx::fill(ink); }
    else if (b->mood == DIZZY) { gfx::begin(); gfx::move(-9, 13); gfx::quad(-4.5f, 7, 0, 13); gfx::quad(4.5f, 19, 9, 13); gfx::stroke(ink, 3); }
    else if (b->mood == SLEEPY) gfx::ellipse(0, 11, 2.6f, 2 + sinf(b->t * 2) * 1.2f, ink);
    else curve(-5 + b->look, 9, b->look, 14, 5 + b->look, 9, ink, 3.2f);
  }
  gfx::restore();
}

void leaf(float x, float y, float len, float w, float r, uint32_t rgb) {
  at(x, y, r);
  gfx::begin(); gfx::move(0, 0); gfx::quad(w, -len / 2, 0, -len); gfx::quad(-w, -len / 2, 0, 0); gfx::fill(rgb);
  gfx::restore();
}

void seedling() {
  float grow = .88f + .42f * b->p.bloom;
  curve(0, -32, sway(2, 3), -44, 0, -50, 0x5a9e35, 4.5f);
  gfx::begin(); gfx::move(0, -38); gfx::cubic(12, -24, 36, -10, 36, 10); gfx::cubic(36, 40, -36, 40, -36, 10); gfx::cubic(-36, -10, -12, -24, 0, -38);
  gfx::fill(0xffcf6b);
  for (int k = -1; k <= 1; k += 2)
    leaf(0, -49, 29 * grow, 17 * grow, k * (.95f - .12f * b->p.perk + 1.5f * b->p.droop + (b->mood == HAPPY ? sinf(b->t * 13) * .22f : 0)) + sway(2, .1f), k < 0 ? 0x8fd14f : 0x6fbb3c);
  face(0, 8, 1, 0x4a2c05, 14, 0xf58b63, true, true);
}

void frog() {
  float eyes = -22 + 4 * b->p.droop;
  for (int k = -1; k <= 1; k += 2) gfx::ellipse(k * 30, 20, 15, 10, 0x4dac45);
  for (int k = -1; k <= 1; k += 2) gfx::ellipse(k * 20, eyes, 14, 14, 0x67c95b);
  gfx::ellipse(0, 4, 40, 27, 0x67c95b);
  gfx::ellipse(0, 17, 23 + 4 * b->p.pop, 12 + 8 * b->p.pop, 0xd6f5a8);
  for (int k = -1; k <= 1; k += 2) gfx::ellipse(k * 22, 28, 11, 4, 0x8ee07c);
  face(0, eyes, .95f, 0x0f3a12, 21, 0, true, false);
  face(0, -8, 1.25f, 0x0f3a12, 16, 0xff9f7f, false, true);
}

void setMood(Buddy& s, Mood m, float seconds = 0) {
  s.mood = m; s.left = seconds; s.idle = 0;
  if (m == SURPRISED) { s.bounce -= 4; s.hop = -150; }
}

void arrive(Buddy& s, int which) {
  s = {}; s.p = POSES[CONTENT]; s.x = SCREEN_W / 2; s.y = SCREEN_H - 9 - FOOT[which]; s.vx = 42;
}

void step(Buddy& s, int which, float d, bool wet) {
  s.t += d; s.idle += d;
  if (s.left > 0 && (s.left -= d) <= 0) { if (s.mood == SURPRISED) setMood(s, HAPPY, 1.2f); else setMood(s, CONTENT); }
  if (s.mood == CONTENT && s.idle > 45) setMood(s, SLEEPY);
  Pose to = POSES[s.mood];
  if (s.mood == SURPRISED) to.pop = s.idle < .6f;
  float k = 1 - expf(-d * (s.mood == SURPRISED ? 22 : 6));
  s.p.perk += (to.perk - s.p.perk) * k; s.p.bloom += (to.bloom - s.p.bloom) * k;
  s.p.pop += (to.pop - s.p.pop) * k; s.p.droop += (to.droop - s.p.droop) * k;
  s.look += ((s.vx > 0 ? 2.5f : -2.5f) - s.look) * k;

  const float speed[] = {1, 1.35f, 0, .35f, 0};
  float go = wet ? 0 : speed[s.mood], ground = SCREEN_H - 9 - FOOT[which];
  bool hit = false;
  if (s.y < ground - 1) s.x += s.vx * d * go * 1.5f;
  s.hop += 560 * d; s.y += s.hop * d;
  if (s.y >= ground) {
    hit = s.hop > 90; s.y = ground; s.hop = 0; s.wait -= d;
    if (s.wait < 0 && go > .1f) { s.hop = s.mood == HAPPY ? -175 : s.mood == CONTENT ? -125 : -50; s.wait = s.mood == HAPPY ? .08f : .45f + chance() * .5f; }
  }
  if (s.x < 54) { s.x = 54; s.vx = fabsf(s.vx); }
  if (s.x > SCREEN_W - 54) { s.x = SCREEN_W - 54; s.vx = -fabsf(s.vx); }
  if (hit) s.bounce += 2.4f;
  s.bounce += (-190 * s.squash - 9 * s.bounce) * d; s.squash += s.bounce * d;
}

void draw(Buddy& s, int which, float shift) {
  b = &s;
  gfx::save(); gfx::translate(shift, 0);
  gfx::begin(); gfx::move(s.x - 26, SCREEN_H - 7); gfx::line(s.x + 26, SCREEN_H - 7); gfx::stroke(0x2b2f2b, 4);
  float q = fmaxf(-.22f, fminf(.22f, s.squash));
  if (s.mood == SLEEPY) q += .05f + sinf(s.t * 2) * .035f;
  at(s.x, s.y + FOOT[which], s.mood == DIZZY ? sinf(s.t * 5) * .2f : 0, 1 + q, 1 - q);
  gfx::translate(0, -FOOT[which]);
  which ? frog() : seedling();
  gfx::restore(); gfx::restore();
}

void drawRain(Buddy& s, float d) {
  cloud += ((raining ? 1 : 0) - cloud) * (1 - expf(-d * 8));
  for (Drop& r : drops) {
    if (!r.on) { if (raining && chance() < d * 1.8f) r = {s.x + chance() * 60 - 30, 34, s.y - 22 + chance() * 30, true}; else continue; }
    r.y += 230 * d;
    if (r.y > r.end) { r.on = false; continue; }
    gfx::begin(); gfx::move(r.x, r.y); gfx::line(r.x, r.y + 6); gfx::stroke(0x6fc6ff, 3);
  }
  if (cloud < .02f) return;
  float x = s.x, y = 20 - 26 * (1 - cloud) + sinf(s.t * 2) * 1.5f;
  const float puffs[][3] = {{-24, 5, 13}, {24, 5, 13}, {-9, -3, 17}, {12, -1, 15}, {0, 9, 26}};
  for (auto& p : puffs) gfx::ellipse(x + p[0], y + p[1], p[2], p[2] == 26 ? 9 : p[2] * .92f, 0xdcebfb);
  gfx::ellipse(x - 7, y + 4, 2.2f, 2.8f, 0x3a5878); gfx::ellipse(x + 7, y + 4, 2.2f, 2.8f, 0x3a5878);
  curve(x - 3.5f, y + 9, x, y + 12.5f, x + 3.5f, y + 9, 0x3a5878, 2);
}

void aim(int way) { side = way; other = (current + way + COUNT) % COUNT; arrive(buddies[other], other); }

void land() {
  current = other; offset = 0; side = 0; settling = false;
  setMood(buddies[current], HAPPY, 1.8f);
  uint8_t v = current;
  board_save("buddy", &v, 1);
  board_log(current ? "Now showing: Frog" : "Now showing: Seedling");
}

void readTouch(uint32_t now) {
  Touch f = board_touch();
  Buddy& s = buddies[current];
  if (f.down && !touching) {
    if (settling) { if (goal != 0) land(); offset = 0; side = 0; settling = false; }
    touching = true; sliding = false; startX = lastX = f.x; startY = f.y; touchedAt = now;
  } else if (f.down) {
    lastX = f.x;
    int dx = f.x - startX, dy = f.y - startY;
    if (!sliding && !raining) {
      if (abs(dx) > 10 && abs(dx) > abs(dy)) sliding = true;
      else if (now - touchedAt > 380) { raining = true; setMood(s, HAPPY); board_log("Rain on"); }
    }
    if (sliding && dx) { int way = dx < 0 ? 1 : -1; if (way != side) aim(way); offset = dx; }
  } else if (touching) {
    touching = false;
    if (raining) { raining = false; setMood(buddies[current], HAPPY, 1.8f); board_log("Rain off"); }
    else if (sliding) {
      float far = fabsf(offset), speed = far / (now - touchedAt + 1);
      goal = side && (far > SCREEN_W / 4 || (far > 16 && speed > .35f)) ? -side * SCREEN_W : 0;
      settling = true;
    } else if (s.mood != DIZZY) { setMood(s, SURPRISED, 2.4f); board_log("Hello"); }
  }
}

void readMotion() {
  Motion m = board_motion();
  float g = sqrtf(m.x * m.x + m.y * m.y + m.z * m.z);
  Buddy& s = buddies[current];
  if (g > 2 && s.mood != DIZZY && !raining) { setMood(s, DIZZY, 3); board_log("Shaken"); }
}
}  // namespace

void app_setup() {
  uint8_t saved = 0;
  if (board_load("buddy", &saved, 1) == 1 && saved < COUNT) { current = saved; board_log("Remembered the last buddy"); }
  arrive(buddies[current], current);
  board_backlight(100);
  last = board_millis();
}

void app_loop() {
  uint32_t now = board_millis();
  float d = fminf(.04f, (now - last) / 1000.f);
  last = now;
  readTouch(now);
  readMotion();
  if (settling) {
    offset += (goal - offset) * (1 - expf(-d * 14));
    if (fabsf(goal - offset) < 1.5f) { if (goal != 0) land(); else { offset = 0; side = 0; settling = false; } }
  }
  step(buddies[current], current, d, raining);
  if (side) step(buddies[other], other, d, false);

  gfx::target(frame, SCREEN_W, SCREEN_H);
  gfx::clear(0);
  draw(buddies[current], current, offset);
  if (side) draw(buddies[other], other, offset + side * SCREEN_W);
  drawRain(buddies[current], d);
  board_draw(0, 0, SCREEN_W, SCREEN_H, frame);
}
