// The line between the firmware and the hardware.
//
// Everything above this file is the same code on the desk and in the simulator.
// Only these functions are different: the real board talks to its chips, and the
// simulator (simulator/board_sim.cpp) talks to a web page.
#pragma once
#include <cstdint>

constexpr int SCREEN_W = 320;  // used sideways
constexpr int SCREEN_H = 172;

struct Touch { bool down; int x, y; };
struct Motion { float x, y, z; };  // in g; lying still reads about 1 in total

uint32_t board_millis();             // since power-on
void board_sleep(uint32_t ms);
uint32_t board_random();

// Sends a rectangle of RGB565 pixels to the screen. Returns once it has been sent.
void board_draw(int x, int y, int w, int h, const uint16_t* pixels);
void board_backlight(int percent);

Touch board_touch();
Motion board_motion();

// Small named values that survive losing power. Load returns the bytes read, 0 if missing.
int board_load(const char* key, void* data, int size);
bool board_save(const char* key, const void* data, int size);

// The USB cable, when its other end is in a computer. Read never waits, and returns how many bytes
// it had. Write does nothing if no one is listening.
int board_usb_read(char* data, int size);
void board_usb_write(const char* text);

void board_log(const char* text);

// The firmware provides these two. Loop is called over and over.
void app_setup();
void app_loop();
