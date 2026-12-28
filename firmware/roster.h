// Who is awake, meaning who you meet when you swipe. Numbers are positions in characters[].
#pragma once

namespace roster {
void load();  // the saved choice, or lineup.h if nothing was chosen since it last changed
int count();
int at(int place);
int placeOf(int which);  // -1 if asleep
int find(const char* name);  // -1 if there's no such buddy
int usualPlace(int which);  // the same, going by lineup.h
bool choose(const int* who, int count);  // everyone awake, in order. False if it couldn't be saved
}
