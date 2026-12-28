// The sheet that slides down over the buddy: jump to someone, or choose who is awake.
#pragma once
#include "board.h"

namespace picker {
void open(int current, Touch finger, uint32_t ms);  // a finger has started pulling it down
bool wanted();   // it has the finger until this is false
bool showing();  // some of it is on screen, perhaps still sliding away
bool covering(); // nothing behind it can be seen
void touch(Touch finger, uint32_t ms);
void step(float seconds);
void draw();
int chosen();    // who was tapped to jump to, once, or -1
}
