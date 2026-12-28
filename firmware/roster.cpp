#include "roster.h"
#include "board.h"
#include "characters.h"
#include "lineup.h"
#include <cstdio>
#include <cstring>

namespace roster {
namespace {
int awake[CHARACTERS], size;

// Changes whenever lineup.h does, so that editing the file wins over an older choice made on the device.
uint32_t fingerprint() {
  uint32_t h = 2166136261u;
  for (const char* name : LINEUP) { for (const char* c = name; *c; c++) h = (h ^ (uint8_t)*c) * 16777619u; h = (h ^ '\n') * 16777619u; }
  return h;
}
void add(const char* name) {
  int which = find(name);
  if (which < 0) {
    char text[64];
    snprintf(text, sizeof text, "No buddy is called %s", name);
    board_log(text);
  } else if (placeOf(which) < 0) awake[size++] = which;
}

struct Saved { uint32_t lineup; char names[CHARACTERS * 16]; };  // names end with a new line
Saved saved;

void save() {
  saved = {};
  saved.lineup = fingerprint();
  int n = 0;
  for (int i = 0; i < size; i++) n += snprintf(saved.names + n, sizeof saved.names - n, "%s\n", characters[awake[i]].name);
  board_save("awake", &saved, sizeof saved.lineup + n + 1);
}
}  // namespace

int count() { return size; }
int at(int place) { return awake[place]; }
int placeOf(int which) {
  for (int i = 0; i < size; i++) if (awake[i] == which) return i;
  return -1;
}
int find(const char* name) {
  for (int i = 0; i < CHARACTERS; i++) if (!strcmp(name, characters[i].name)) return i;
  return -1;
}

void load() {
  size = 0;
  saved = {};
  if (board_load("awake", &saved, sizeof saved - 1) > 4 && saved.lineup == fingerprint())
    for (char* name = strtok(saved.names, "\n"); name; name = strtok(nullptr, "\n")) add(name);
  if (!size) for (const char* name : LINEUP) add(name);
  if (!size) for (int i = 0; i < CHARACTERS; i++) awake[size++] = i;
}

bool toggle(int which) {
  int place = placeOf(which);
  if (place >= 0) {
    if (size == 1) return false;
    size--;
    for (int i = place; i < size; i++) awake[i] = awake[i + 1];
  } else {
    int to = 0;
    while (to < size && awake[to] < which) to++;
    for (int i = size++; i > to; i--) awake[i] = awake[i - 1];
    awake[to] = which;
  }
  save();
  return true;
}
}  // namespace roster
