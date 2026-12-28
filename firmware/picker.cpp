#include "picker.h"
#include "characters.h"
#include "gfx.h"
#include "roster.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace picker {
namespace {
constexpr float LEAVE_AFTER = 30;  // seconds without a touch before it puts itself away
constexpr int EDIT = -1, DONE = -2, NOTHING = -3;  // tiles that aren't buddies
constexpr int ACROSS = 3, PER_PAGE = 6;
constexpr float TILE_W = 100, TILE_H = 77, STEP_X = 106, STEP_Y = 80, LEFT_EDGE = 4, TOP_EDGE = 3;
constexpr uint32_t DARK = 0x0d1410, WHITE = 0xffffff, INK = 0x17351f, GREEN = 0x8fdc7a;

bool editing, want;
int page, here, picked = -1;
float sheet;  // 0 is away, 1 is all the way down
float slide, goal;  // sideways, between pages
bool settling;
float clock_, idle, noteLeft, hop[CHARACTERS];
char note[40];  // pops up for a moment, on the row that wasn't tapped
bool noteOnTop;

enum Axis { STILL, SIDEWAYS, UP_DOWN };
bool down, wasOpen;
Axis axis;
int startX, startY, lastX, lastY;
uint32_t startedAt;

int items() { return editing ? CHARACTERS + 1 : roster::count() + 1; }
int pages() { return (items() + PER_PAGE - 1) / PER_PAGE; }
int item(int i) {
  if (i >= items()) return NOTHING;
  if (i == items() - 1) return editing ? DONE : EDIT;
  return editing ? i : roster::at(i);
}
void show(bool edit) {
  editing = edit; want = true; slide = 0; settling = false; noteLeft = 0;
  int place = roster::placeOf(here);
  page = edit || place < 0 ? 0 : place / PER_PAGE;
}
void leave() { want = false; slide = 0; settling = false; }
void settle() { if (goal != 0) page -= goal > 0 ? 1 : -1; slide = 0; settling = false; }
bool atEnd() { return slide > 0 ? page == 0 : page == pages() - 1; }

void tap(int x, int y) {
  int row = y * 2 / SCREEN_H, which = item(page * PER_PAGE + row * ACROSS + x * ACROSS / SCREEN_W);
  if (which == NOTHING) return;
  if (which == EDIT) return show(true);
  if (which == DONE) return leave();
  if (!editing) { picked = which; return leave(); }
  const char* name = characters[which].name;
  if (!roster::toggle(which)) snprintf(note, sizeof note, "Someone has to stay!");
  else snprintf(note, sizeof note, roster::placeOf(which) < 0 ? "%s is asleep" : "%s is awake!", name);
  noteLeft = 1.6f; noteOnTop = row == 1;
  hop[which] = clock_;
  board_log(note);
}

void tile(int which, float x, float y) {
  if (x > SCREEN_W || x + TILE_W < 0) return;
  if (which < 0) {
    gfx::box(x, y, TILE_W, TILE_H, 14, which == DONE ? GREEN : 0xffd95a);
    gfx::text(x + TILE_W / 2, y + TILE_H / 2 + 1, which == DONE ? "Done" : "Edit", 24, INK, gfx::CENTER);
    return;
  }
  const Character& c = characters[which];
  bool on = !editing || roster::placeOf(which) >= 0;
  if (!editing && which == here) { gfx::box(x, y, TILE_W, TILE_H, 14, WHITE); gfx::box(x + 3, y + 3, TILE_W - 6, TILE_H - 6, 11, 0x2f5b40); }
  else gfx::box(x, y, TILE_W, TILE_H, 14, on ? 0x2f5b40 : 0x1b211d);

  Mood mood = on ? CONTENT : SLEEPY;
  float size = .64f * (1 + .22f * fmaxf(0, 1 - (clock_ - hop[which]) * 3));
  gfx::window(x, y, TILE_W, TILE_H);
  gfx::save();
  gfx::translate(x + TILE_W / 2, y + TILE_H - 7 - c.foot * size); gfx::scale(size, size);
  drawCharacter(which, mood, POSES[mood], which * .7f + 1 + (on ? 0 : clock_ * .6f));
  gfx::restore();
  if (!on) { gfx::alpha(.63f); gfx::box(x, y, TILE_W, TILE_H, 0, DARK); gfx::alpha(1); }
  gfx::noWindow();
  if (editing && on) {
    float cx = x + TILE_W - 12, cy = y + 12;
    gfx::ellipse(cx, cy, 9, 9, GREEN);
    gfx::begin(); gfx::move(cx - 4, cy); gfx::line(cx - 1, cy + 3.5f); gfx::line(cx + 5, cy - 3.5f); gfx::stroke(INK, 2.6f);
  }
}
}  // namespace

void open(int current, Touch f, uint32_t ms) {
  here = current;
  for (float& h : hop) h = -9;
  clock_ = idle = 0;
  show(false);
  down = true; wasOpen = false; axis = UP_DOWN; startX = lastX = f.x; startY = lastY = f.y; startedAt = ms;
}
bool wanted() { return want || down; }
bool showing() { return sheet > 0 || wanted(); }
bool covering() { return sheet >= 1; }
int chosen() { int c = picked; picked = -1; return c; }

void touch(Touch f, uint32_t ms) {
  if (f.down) {
    idle = 0;
    if (!down) {
      if (settling) settle();
      down = true; wasOpen = want; axis = STILL; startX = f.x; startY = f.y; startedAt = ms;
    }
    lastX = f.x; lastY = f.y;
    int dx = f.x - startX, dy = f.y - startY;
    if (axis == STILL && (abs(dx) > 9 || abs(dy) > 9)) axis = abs(dx) > abs(dy) ? SIDEWAYS : UP_DOWN;
    if (axis == UP_DOWN) sheet = fmaxf(0, fminf(1, wasOpen + dy / (float)SCREEN_H));
    if (axis == SIDEWAYS) { slide = dx; if (atEnd()) slide *= .25f; }  // stretches a little at the ends
  } else if (down) {
    down = false;
    bool quick = ms - startedAt < 350;
    int dy = lastY - startY;
    if (axis == STILL) tap(startX, startY);
    else if (axis == SIDEWAYS) {
      goal = !atEnd() && fabsf(slide) > (quick ? 16 : SCREEN_W / 4) ? (slide > 0 ? SCREEN_W : -SCREEN_W) : 0;
      settling = true;
    } else {
      bool far = abs(dy) > (quick ? 16 : 50);
      if (wasOpen ? far && dy < 0 : !(far && dy > 0)) leave();
    }
  }
}

void step(float d) {
  clock_ += d; idle += d; noteLeft -= d;
  if (want && !down && idle > LEAVE_AFTER) leave();
  float k = 1 - expf(-d * 14);
  if (!(down && axis == UP_DOWN)) {
    sheet += (want - sheet) * k;
    if (fabsf(want - sheet) < .004f) sheet = want;
  }
  if (settling) { slide += (goal - slide) * k; if (fabsf(goal - slide) < 1.5f) settle(); }
}

void draw() {
  gfx::save();
  gfx::translate(0, roundf((sheet - 1) * SCREEN_H));
  gfx::box(0, 0, SCREEN_W, SCREEN_H, 0, DARK);
  for (int q = page - 1; q <= page + 1; q++)
    for (int j = 0; q >= 0 && j < PER_PAGE; j++) {
      int which = item(q * PER_PAGE + j);
      if (which != NOTHING) tile(which, (q - page) * SCREEN_W + slide + LEFT_EDGE + j % ACROSS * STEP_X, TOP_EDGE + j / ACROSS * STEP_Y);
    }
  for (int q = 0, n = pages(); q < n; q++) {
    float r = q == page ? 4 : 3;
    gfx::ellipse(SCREEN_W / 2 + (q - (n - 1) / 2.f) * 14, 166, r, r, q == page ? WHITE : 0x7d8a80);
  }
  if (noteLeft > 0) {
    float w = gfx::textWidth(note, 20) + 28, y = noteOnTop ? 24 : 142;
    gfx::box((SCREEN_W - w) / 2, y - 16, w, 32, 16, WHITE);
    gfx::text(SCREEN_W / 2, y, note, 20, INK, gfx::CENTER);
  }
  gfx::restore();
}
}  // namespace picker
