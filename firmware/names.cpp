// What each buddy is called on screen: the name chosen on the page (site/) if there is one, then
// the one in names/names.txt, by way of names/names.py, then the one it started with.
#include "board.h"
#include "characters.h"
#include "given_names.h"
#include "roster.h"
#include <cstdio>
#include <cstring>

namespace {
constexpr int LONGEST = 16, LONGEST_WORD = 11;  // the same as in names/names.py
char chosen[CHARACTERS][LONGEST + 1];
char saved[CHARACTERS * 34];  // "Frog", tab, "Kevin", new line, and so on
}

const char* usualName(int which) {
  const char* name = characters[which].name;
  for (auto& given : GIVEN_NAMES) if (!strcmp(given[0], name)) return given[1];
  return name;
}
const char* nameOf(int which) { return *chosen[which] ? chosen[which] : usualName(which); }

bool nameFits(const char* name) {
  int length = strlen(name), run = 0;
  if (!length || length > LONGEST || *name == ' ' || name[length - 1] == ' ') return false;
  for (; *name; name++) {
    if (*name < ' ' || *name > '~') return false;
    run = *name == ' ' ? 0 : run + 1;
    if (run > LONGEST_WORD) return false;
  }
  return true;
}

void loadNames() {
  memset(chosen, 0, sizeof chosen);
  memset(saved, 0, sizeof saved);
  board_load("names", saved, sizeof saved - 1);
  for (char* row = strtok(saved, "\n"); row; row = strtok(nullptr, "\n")) {
    char* name = strchr(row, '\t');
    if (!name) continue;
    *name++ = 0;
    int which = roster::find(row);
    if (which >= 0 && nameFits(name)) strcpy(chosen[which], name);
  }
}

bool chooseNames(const char* const* names) {
  int n = 0;
  *saved = 0;
  for (int i = 0; i < CHARACTERS; i++) {
    snprintf(chosen[i], sizeof chosen[i], "%s", names[i] ? names[i] : "");
    if (*chosen[i]) n += snprintf(saved + n, sizeof saved - n, "%s\t%s\n", characters[i].name, chosen[i]);
  }
  return board_save("names", saved, n + 1);
}
