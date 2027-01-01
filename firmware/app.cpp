// The desk buddy: moods, movement and touch. How each buddy looks is in characters.cpp.
// Tap for a hello, tap 5 times quickly or shake for dizzy, hold for rain, swipe sideways
// to switch. Who is awake is chosen on a computer (site/), which talks to cable.cpp.
#include "board.h"
#include "cable.h"
#include "characters.h"
#include "gfx.h"
#include "roster.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
constexpr uint32_t THIRSTY_AFTER = 4 * 60 * 60 * 1000;  // since the last rain, or since this buddy came on screen
constexpr float SLEEPY_AFTER = 10 * 60;                 // seconds without a touch: 10 minutes
constexpr float HAPPY_FOR = 1.8f, DIZZY_FOR = 3, HELLO_FOR = 2.4f, SOAKED_IN = 2.4f;
constexpr float TIME_WRAP = 3141.5927f;  // a whole number of every sway, so nothing jumps when time starts over

struct Buddy {
  int which;
  Mood mood; Pose p;
  float t, x, y, vx, vy, hop, wait, left, idle, squash, bounce;
  bool named;  // saying its own name
  bool thirsty;
  float wet;  // 0 to 1, how much of a thirst has been rained away
};
struct Drop { float x, y, end; bool on; };
struct Piece { Bit kind; uint32_t rgb; float x, y, vx, vy, turn, life; };

uint16_t frame[SCREEN_W * SCREEN_H];
Buddy now, next;  // next is only used while sliding
Drop drops[24];
Piece pieces[28];
uint32_t last;

// touch
bool touching, sliding, ignoring, raining;
int startX, startY;
uint32_t touchedAt, taps[5];
// sliding between buddies
float offset, goal, cloud;
int side;  // 1 brings the next buddy in from the right, -1 from the left, 0 none
bool settling;
uint32_t watered;  // when the buddy on screen last had water, or arrived

float chance() { return (board_random() & 0xffff) / 65536.f; }
const Character& looks(const Buddy& s) { return characters[s.which]; }
float ground(const Buddy& s) { return SCREEN_H - 9 - looks(s).foot; }
Mood resting(const Buddy& s) { return s.thirsty ? THIRSTY : CONTENT; }

void drop(const Piece& piece) {
  for (Piece& q : pieces) if (q.life <= 0) { q = piece; return; }
}

void setMood(Buddy& s, Mood m, float seconds = 0) {
  s.mood = m; s.left = seconds; s.idle = 0; s.named = false;
  if (m == SURPRISED) {
    const Character& c = looks(s);
    s.bounce -= 4;
    if (c.move == HOP) s.hop = -150;
    for (int i = 0; i < c.bits; i++) {
      float a = -3.14159f * (c.bits == 1 ? .3f : (i + .5f) / c.bits);
      drop({c.bit, c.bitColor, s.x + cosf(a) * 28, s.y - 18 + sinf(a) * 24, cosf(a) * (60 + chance() * 50), sinf(a) * 70 - 20, chance() * 2 - 1, 1.6f});
    }
  }
  if (m == HAPPY) for (int i = -1; i <= 1; i++) drop({HEART, 0xff8fb0, s.x + i * 30, s.y - 30, i * 14.f, -55, 0, 1.1f});
}

// Everyone arrives fresh: whatever state they were in last time is gone.
void arrive(Buddy& s, int which) {
  s = {};
  s.which = which; s.mood = CONTENT; s.p = POSES[s.mood];
  s.x = SCREEN_W / 2; s.y = ground(s); s.vx = 42; s.vy = -42;
  s.t = which * .7f;
}

void movePieces(float d) {
  for (Piece& q : pieces) {
    if (q.life <= 0) continue;
    q.life -= d * (q.kind == SEED ? .6f : .8f);
    if (q.kind == HEART) q.vy *= .98f;
    else if (q.kind == SEED) { q.vy *= .985f; q.vx *= .99f; }
    else if (q.kind == DOT) q.vy += 200 * d;
    else { q.vy += 90 * d; q.vx = sinf(q.life * 7) * 45; q.turn = sinf(q.life * 7) * .9f; }
    q.x += q.vx * d; q.y += q.vy * d;
  }
}

Pose blend(const Pose& a, const Pose& b, float k) {
  return {a.perk + (b.perk - a.perk) * k, a.bloom + (b.bloom - a.bloom) * k, a.pop + (b.pop - a.pop) * k,
          a.droop + (b.droop - a.droop) * k, a.fade + (b.fade - a.fade) * k, a.look + (b.look - a.look) * k};
}

void step(Buddy& s, float d, bool rained) {
  const Character& c = looks(s);
  s.t += d; if (s.t > TIME_WRAP) s.t -= TIME_WRAP;
  s.idle = rained ? 0 : s.idle + d;
  if (s.left > 0 && (s.left -= d) <= 0) { if (s.mood == SURPRISED) setMood(s, HAPPY, 1.2f); else setMood(s, resting(s)); }
  if (!rained && s.thirsty && (s.mood == CONTENT || s.mood == SLEEPY)) setMood(s, THIRSTY);
  if (s.mood == CONTENT && s.idle > SLEEPY_AFTER) setMood(s, SLEEPY);

  Pose to = POSES[s.mood];
  if (s.mood == THIRSTY || (rained && s.thirsty)) to = blend(to, POSES[HAPPY], s.wet);
  if (s.mood == SURPRISED) to.pop = s.idle < .6f;
  to.look = s.vx > 0 ? 2.5f : -2.5f;
  s.p = blend(s.p, to, 1 - expf(-d * (s.mood == SURPRISED ? 22 : 6)));

  const float speed[MOODS] = {1, 1.35f, 0, .35f, 0, .2f};
  float go = rained ? 0 : speed[s.mood], floor = ground(s), wall = c.wide ? 72 : 54;
  bool hit = false;
  if (c.move == HOP) {
    if (s.y < floor - 1) s.x += s.vx * d * go * 1.5f;
    s.hop += 560 * d; s.y += s.hop * d;
    if (s.y >= floor) {
      hit = s.hop > 90; s.y = floor; s.hop = 0; s.wait -= d;
      if (s.wait < 0 && go > .1f) { s.hop = s.mood == HAPPY ? -175 : s.mood == CONTENT ? -125 : -50; s.wait = s.mood == HAPPY ? .08f : .45f + chance() * .5f; }
    }
  } else {
    s.x += s.vx * d * go;
    if (s.mood == THIRSTY || s.mood == SLEEPY) s.y += (floor - s.y) * (1 - expf(-d * 3));
    else if (go < .1f) {}  // stays where it is for a hello, or under the rain
    else if (c.move == FLOAT) { s.y += (94 + sinf(s.t * 1.1f + s.which) * 16 - s.y) * (1 - expf(-d * 3)); s.x += sinf(s.t * 1.6f) * 14 * d; }
    else {
      s.y += s.vy * d * go;
      if (s.y < 66) { s.y = 66; s.vy = fabsf(s.vy); hit = true; }
      if (s.y > floor) { s.y = floor; s.vy = -fabsf(s.vy); hit = true; }
    }
  }
  if (s.x < wall) { hit |= s.vx < 0; s.x = wall; s.vx = fabsf(s.vx); }
  if (s.x > SCREEN_W - wall) { hit |= s.vx > 0; s.x = SCREEN_W - wall; s.vx = -fabsf(s.vx); }
  if (hit) s.bounce += 2.4f;
  s.bounce += (-190 * s.squash - 9 * s.bounce) * d; s.squash += s.bounce * d;
}

void draw(const Buddy& s, float shift) {
  const Character& c = looks(s);
  gfx::save(); gfx::translate(shift, 0);
  if (c.move == HOP) { gfx::begin(); gfx::move(s.x - 26, SCREEN_H - 7); gfx::line(s.x + 26, SCREEN_H - 7); gfx::stroke(0x2b2f2b, 4); }
  float q = fmaxf(-.22f, fminf(.22f, s.squash));
  if (s.mood == SLEEPY) q += .05f + sinf(s.t * 2) * .035f;
  if (s.mood == THIRSTY) q += .07f;
  gfx::translate(s.x, s.y + c.foot);
  if (s.mood == DIZZY) gfx::rotate(sinf(s.t * 5) * .2f);
  gfx::scale(1 + q, 1 - q);
  gfx::translate(0, -c.foot);
  drawCharacter(s.which, s.mood, s.p, s.t);
  gfx::restore();
}

void drawPieces(float shift) {
  gfx::save(); gfx::translate(shift, 0);
  for (const Piece& q : pieces) if (q.life > 0) drawBit(q.kind, q.rgb, q.x, q.y, q.turn, q.life);
  gfx::restore();
}

// Large words beside the buddy, on whichever side has room, shrunk until they fit.
void say(const Buddy& s, const char* words) {
  bool right = s.x < SCREEN_W / 2;
  float gap = looks(s).wide ? 82 : 64, x = s.x + (right ? gap : -gap), room = (right ? SCREEN_W - x : x) - 10;
  char text[80];
  const char* rows[8];
  int count = 0;
  float size = 28;
  for (; size >= 9; size--) {  // break into rows at the spaces
    snprintf(text, sizeof text, "%s", words);
    bool fits = true;
    count = 0;
    for (char* word = strtok(text, " "); word; word = strtok(nullptr, " ")) {
      if (count) {
        char* gapBefore = word - 1;
        *gapBefore = ' ';
        if (gfx::textWidth(rows[count - 1], size) <= room) continue;
        *gapBefore = 0;
      }
      if (count == 8) { fits = false; break; }
      rows[count++] = word;
      if (gfx::textWidth(word, size) > room) fits = false;
    }
    if (fits && count * size * 1.18f <= SCREEN_H - 16) break;
  }
  float tall = size * 1.18f, half = count * tall / 2, middle = fmaxf(8 + half, fminf(SCREEN_H - 8 - half, count > 1 ? SCREEN_H / 2 : s.y - 14));
  for (int i = 0; i < count; i++) gfx::text(x, middle + (i - (count - 1) / 2.f) * tall, rows[i], size, 0xffffff, right ? gfx::LEFT : gfx::RIGHT);
}

void drawRain(const Buddy& s, float d) {
  cloud += ((raining ? 1 : 0) - cloud) * (1 - expf(-d * 8));
  for (Drop& r : drops) {
    if (!r.on) { if (raining && chance() < d * 1.8f) r = {s.x + chance() * 60 - 30, 34, s.y - 22 + chance() * 30, true}; else continue; }
    r.y += 230 * d;
    if (r.y > r.end) { r.on = false; continue; }
    gfx::begin(); gfx::move(r.x, r.y); gfx::line(r.x, r.y + 6); gfx::stroke(0x6fc6ff, 3);
  }
  if (cloud < .02f) return;
  float x = s.x, y = 20 - 26 * (1 - cloud) + sinf(s.t * 2) * 1.5f;
  const float puffs[][3] = {{-24, 5, 13}, {24, 5, 13}, {-9, -3, 17}, {12, -1, 15}};
  for (auto& p : puffs) gfx::ellipse(x + p[0], y + p[1], p[2], p[2] * .92f, 0xdcebfb);
  gfx::box(x - 36, y + 2, 72, 16, 8, 0xdcebfb);
  gfx::ellipse(x - 7, y + 4, 2.2f, 2.8f, 0x3a5878); gfx::ellipse(x + 7, y + 4, 2.2f, 2.8f, 0x3a5878);
  gfx::begin(); gfx::move(x - 3.5f, y + 9); gfx::quad(x, y + 12.5f, x + 3.5f, y + 9); gfx::stroke(0x3a5878, 2);
}

void water(uint32_t ms, float d) {
  if (ms - watered > THIRSTY_AFTER && !now.thirsty) { now.thirsty = true; now.wet = 0; board_log("Thirsty"); }
  if (!raining) { now.wet = fmaxf(0, now.wet - d * .5f); return; }
  if (!now.thirsty) { watered = ms; return; }
  now.wet += d / SOAKED_IN;
  now.mood = now.wet > .5f ? HAPPY : THIRSTY;
  if (now.wet >= 1) { now.thirsty = false; now.wet = 0; watered = ms; now.mood = HAPPY; board_log("Watered"); }
}

void aim(int way) { side = way; arrive(next, roster::at((roster::placeOf(now.which) + way + roster::count()) % roster::count())); }
void stay() { offset = 0; side = 0; settling = false; }

void meet() {  // says hello by name, and is remembered
  watered = last;  // not a newer reading, which would be ahead of the rest of this loop
  memset(taps, 0, sizeof taps);
  for (Piece& q : pieces) q.life = 0;
  setMood(now, HAPPY, HAPPY_FOR);
  now.named = true;
  const char* name = looks(now).name;
  board_save("buddy", name, strlen(name));
  char text[48];
  snprintf(text, sizeof text, "Now showing: %s", nameOf(now.which));
  board_log(text);
  cable::showing(now.which);
}
void land() { now = next; stay(); meet(); }

void tapped(uint32_t ms) {
  for (int i = 0; i < 4; i++) taps[i] = taps[i + 1];
  taps[4] = ms;
  if (now.mood == DIZZY) return;
  if (taps[0] && ms - taps[0] < 2200) { memset(taps, 0, sizeof taps); setMood(now, DIZZY, DIZZY_FOR); board_log("Dizzy"); }
  else { setMood(now, SURPRISED, HELLO_FOR); board_log("Hello"); }
}

void readTouch(uint32_t ms) {
  Touch f = board_touch();
  if (f.down && !touching) {
    if (settling) { if (goal != 0) land(); else stay(); }
    touching = true; sliding = ignoring = false; startX = f.x; startY = f.y; touchedAt = ms;
  } else if (f.down) {
    int dx = f.x - startX, dy = f.y - startY;
    if (!sliding && !raining && !ignoring) {
      if (abs(dy) > 10 && abs(dy) > abs(dx)) ignoring = true;  // swiping up or down does nothing
      else if (abs(dx) > 10) sliding = true;
      else if (ms - touchedAt > 380) { raining = true; now.left = 0; if (!now.thirsty) now.mood = HAPPY; board_log("Rain on"); }
    }
    if (sliding && dx) { int way = dx < 0 ? 1 : -1; if (way != side) aim(way); offset = dx; }
  } else if (touching) {
    touching = false;
    if (raining) { raining = false; if (now.thirsty) setMood(now, THIRSTY); else setMood(now, HAPPY, HAPPY_FOR); board_log("Rain off"); }
    else if (sliding) {
      float far = fabsf(offset), speed = far / (ms - touchedAt + 1);
      goal = side && (far > SCREEN_W / 4 || (far > 16 && speed > .35f)) ? -side * SCREEN_W : 0;
      settling = true;
    } else if (!ignoring) tapped(ms);
  }
}

void readMotion() {
  Motion m = board_motion();
  float g = sqrtf(m.x * m.x + m.y * m.y + m.z * m.z);
  if (g > 2 && now.mood != DIZZY && !raining) { setMood(now, DIZZY, DIZZY_FOR); board_log("Shaken"); }
}

void bring(int which) {  // straight on screen, whatever was going on
  stay();
  raining = sliding = false; ignoring = true;  // a finger already down has to lift first
  arrive(now, which);
  meet();
}

void readCable() {
  int which;
  switch (cable::listen(now.which, which)) {
    case cable::HELLO: if (!raining) setMood(now, HAPPY, HAPPY_FOR); board_log("Talking to a computer"); break;
    case cable::LINEUP:
      if (roster::placeOf(now.which) < 0) bring(roster::at(0));
      else if (side && roster::placeOf(next.which) < 0) { stay(); sliding = false; ignoring = true; }
      break;
    case cable::SHOW: bring(which); break;
    case cable::NOTHING: break;
  }
}
}  // namespace

void app_setup() {
  char saved[24] = {};
  roster::load();
  loadNames();
  int which = roster::at(0);
  if (board_load("buddy", saved, sizeof saved - 1) > 0 && roster::placeOf(roster::find(saved)) >= 0) { which = roster::find(saved); board_log("Remembered the last buddy"); }
  arrive(now, which);
  board_backlight(100);
  last = watered = board_millis();
}

void app_loop() {
  uint32_t ms = board_millis();
  float d = fminf(.04f, (ms - last) / 1000.f);
  last = ms;
  readCable();
  readTouch(ms);
  readMotion();
  water(ms, d);
  if (settling) {
    offset += (goal - offset) * (1 - expf(-d * 14));
    if (fabsf(goal - offset) < 1.5f) { if (goal != 0) land(); else stay(); }
  }
  step(now, d, raining);
  if (side) step(next, d, false);
  movePieces(d);

  gfx::target(frame, SCREEN_W, SCREEN_H);
  gfx::clear(0);
  draw(now, offset);
  drawPieces(offset);
  if (now.named) {
    char name[32];
    snprintf(name, sizeof name, "%s!", nameOf(now.which));
    gfx::save(); gfx::translate(offset, 0); say(now, name); gfx::restore();
  }
  if (side) draw(next, offset + side * SCREEN_W);
  drawRain(now, d);
  board_draw(0, 0, SCREEN_W, SCREEN_H, frame);
}
