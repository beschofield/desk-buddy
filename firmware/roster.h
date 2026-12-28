// Who is awake, meaning who you meet when you swipe. Numbers are positions in characters[].
#pragma once

namespace roster {
void load();  // the saved choice, or lineup.h if nothing was chosen since it last changed
int count();
int at(int place);
int placeOf(int which);  // -1 if asleep
int find(const char* name);  // -1 if there's no such buddy
bool toggle(int which);  // wakes or puts to sleep, and saves. False if it's the last one awake.
}
