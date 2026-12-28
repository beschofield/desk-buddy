// The simulator's half of firmware/board.h. Each call goes straight to the web page
// (simulator/page.html), which stands in for the screen, touch, motion sensor and flash.
#include "../firmware/board.h"
#include <cstring>

#define PAGE(name) __attribute__((import_module("board"), import_name(name))) extern "C"
PAGE("millis") uint32_t page_millis();
PAGE("sleep") void page_sleep(uint32_t ms);
PAGE("random") uint32_t page_random();
PAGE("draw") void page_draw(int x, int y, int w, int h, const uint16_t* pixels);
PAGE("backlight") void page_backlight(int percent);
PAGE("touch") int page_touch(int* xy);
PAGE("motion") void page_motion(float* xyz);
PAGE("load") int page_load(const char* key, int key_length, void* data, int size);
PAGE("save") int page_save(const char* key, int key_length, const void* data, int size);
PAGE("usb_read") int page_usb_read(char* data, int size);
PAGE("usb_write") void page_usb_write(const char* text, int length);
PAGE("log") void page_log(const char* text, int length);

uint32_t board_millis() { return page_millis(); }
void board_sleep(uint32_t ms) { page_sleep(ms); }
uint32_t board_random() { return page_random(); }
void board_draw(int x, int y, int w, int h, const uint16_t* p) { page_draw(x, y, w, h, p); }
void board_backlight(int percent) { page_backlight(percent); }
Touch board_touch() { int xy[2] = {0, 0}; bool down = page_touch(xy); return {down, xy[0], xy[1]}; }
Motion board_motion() { float v[3] = {0, 0, 0}; page_motion(v); return {v[0], v[1], v[2]}; }
int board_load(const char* k, void* d, int n) { return page_load(k, strlen(k), d, n); }
bool board_save(const char* k, const void* d, int n) { return page_save(k, strlen(k), d, n); }
int board_usb_read(char* d, int n) { return page_usb_read(d, n); }
void board_usb_write(const char* s) { page_usb_write(s, strlen(s)); }
void board_log(const char* s) { page_log(s, strlen(s)); }

#ifndef FIRMWARE_LABEL
#define FIRMWARE_LABEL "unlabelled build"
#endif
#define EXPORT __attribute__((used, visibility("default"))) extern "C"
EXPORT void setup() { app_setup(); }
EXPORT void loop() { app_loop(); }
EXPORT const char* label() { return FIRMWARE_LABEL; }
