#include "cable.h"
#include "board.h"
#include "characters.h"
#include "roster.h"
#include <cstdio>
#include <cstring>

namespace cable {
namespace {
char line[1400];  // room for the longest: a name for everyone
int length;
bool tooLong;

void say(const char* text) {  // in one go, so that a log message can't land in the middle
  char out[120];
  snprintf(out, sizeof out, "@%s\n", text);
  board_usb_write(out);
}
void refuse(const char* why) { char text[80]; snprintf(text, sizeof text, "no\t%s", why); say(text); }

// Cuts the next word off the front. Null when there are none left.
char* word(char*& rest) {
  if (!rest) return nullptr;
  char* start = rest;
  rest = strchr(start, '\t');
  if (rest) *rest++ = 0;
  return start;
}

void introduce(int current) {
  char text[100];
  say("buddies\t1");
  for (int i = 0; i < CHARACTERS; i++) {
    snprintf(text, sizeof text, "buddy\t%s\t%s\t%s\t%d\t%d", characters[i].name, nameOf(i), usualName(i), roster::placeOf(i), roster::usualPlace(i));
    say(text);
  }
  showing(current);
  say("ready");
}

bool lineup(char* rest) {
  int who[CHARACTERS], count = 0;
  while (char* name = word(rest)) {
    int which = roster::find(name);
    if (which < 0) { refuse("There's no such buddy"); return false; }
    for (int i = 0; i < count; i++) if (who[i] == which) { refuse("Someone is there twice"); return false; }
    who[count++] = which;
  }
  if (!count) { refuse("Someone has to stay"); return false; }
  if (!roster::choose(who, count)) { refuse("It couldn't be saved"); return true; }
  say("ok");
  return true;
}

void rename(char* rest) {
  const char* names[CHARACTERS] = {};
  while (char* buddy = word(rest)) {
    char* name = word(rest);
    int which = roster::find(buddy);
    if (which < 0) { refuse("There's no such buddy"); return; }
    if (!name || !nameFits(name)) { refuse("That name doesn't fit"); return; }
    names[which] = name;
  }
  if (chooseNames(names)) say("ok"); else refuse("It couldn't be saved");
}

Asked answer(int current, int& which) {
  char* rest = line;
  const char* ask = word(rest);
  if (!strcmp(ask, "hello")) { introduce(current); return HELLO; }
  if (!strcmp(ask, "awake")) return lineup(rest) ? LINEUP : NOTHING;
  if (!strcmp(ask, "names")) { rename(rest); return NOTHING; }
  if (!strcmp(ask, "show")) {
    const char* name = word(rest);
    which = name ? roster::find(name) : -1;
    if (which < 0 || roster::placeOf(which) < 0) { refuse("That buddy isn't awake"); return NOTHING; }
    say("ok");
    return SHOW;
  }
  if (*ask) refuse("What?");
  return NOTHING;
}
}  // namespace

Asked listen(int current, int& which) {
  char c;
  while (board_usb_read(&c, 1) == 1) {
    if (c == '\r') continue;
    if (c != '\n') { if (length < int(sizeof line) - 1) line[length++] = c; else tooLong = true; continue; }
    line[length] = 0;
    bool whole = !tooLong;
    length = 0; tooLong = false;
    if (whole) return answer(current, which);
    refuse("That was too long");
    return NOTHING;
  }
  return NOTHING;
}

void showing(int which) {
  char text[40];
  snprintf(text, sizeof text, "showing\t%s", characters[which].name);
  say(text);
}
}  // namespace cable
