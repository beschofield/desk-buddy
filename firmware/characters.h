// The 35 buddies: how each one looks and moves. The designs come from index.html.
#pragma once
#include <cstdint>

enum Mood { CONTENT, HAPPY, SURPRISED, DIZZY, SLEEPY, THIRSTY, MOODS };

// How far each part of a mood has taken hold, mostly 0 to 1. Look is which way the eyes point.
struct Pose { float perk, bloom, pop, droop, fade, look; };
extern const Pose POSES[MOODS];

enum Move { HOP, BOUNCE, FLOAT };
enum Bit { LEAF, PETAL, DOT, SEED, HEART };  // what falls off with a hello

struct Character {
  const char* name;  // never changes: lineup.h and the saved choices use it. To show a name, use nameOf
  Move move;
  float foot;  // from the middle to the ground
  bool wide;
  Bit bit;
  uint32_t bitColor;
  int bits;
  void (*draw)();
};
constexpr int CHARACTERS = 35;
extern const Character characters[CHARACTERS];

// Names, in names.cpp
const char* nameOf(int which);     // what to show
const char* usualName(int which);  // what it would be without the page's choice
bool nameFits(const char* name);
void loadNames();
bool chooseNames(const char* const* names);  // one for each buddy, null for its usual name. False if it couldn't be saved

// Draws around the current origin. Time only drives the movement, in seconds.
void drawCharacter(int which, Mood mood, const Pose& pose, float time);
void drawBit(Bit bit, uint32_t rgb, float x, float y, float turn, float fade);
