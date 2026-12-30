// The real board's half of firmware/board.h, for the Waveshare ESP32-C6-Touch-LCD-1.47.
//
// Pins, chip addresses and the screen's startup list are from Waveshare's examples (Apache 2.0):
// https://github.com/waveshareteam/ESP32-C6-Touch-LCD-1.47
#include "../../firmware/board.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <unistd.h>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "esp_err.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_io.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/stream_buffer.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"

namespace {
// Turns the picture and the touches around together, if the USB socket ends up on the wrong side.
constexpr bool UPSIDE_DOWN = false;

constexpr gpio_num_t LCD_CLOCK = GPIO_NUM_1, LCD_DATA = GPIO_NUM_2, LCD_CS = GPIO_NUM_14, LCD_DC = GPIO_NUM_15,
                     LCD_RESET = GPIO_NUM_22, LCD_LIGHT = GPIO_NUM_23;
constexpr gpio_num_t I2C_DATA = GPIO_NUM_18, I2C_CLOCK = GPIO_NUM_19, TOUCH_RESET = GPIO_NUM_20;
constexpr int TOUCH_ADDRESS = 0x63, MOTION_ADDRESS = 0x6B;
constexpr int FRAME_MS = 16;  // no faster than 60 pictures a second
constexpr char TAG[] = "buddy";

void wait(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }

// ---- Screen ----

struct Command { uint8_t code, count, data[32]; };
const Command STARTUP[] = {
  {0xDF, 2, {0x98, 0x53}}, {0xDF, 2, {0x98, 0x53}}, {0xB2, 1, {0x23}}, {0xB7, 4, {0x00, 0x47, 0x00, 0x6F}},
  {0xBB, 6, {0x1C, 0x1A, 0x55, 0x73, 0x63, 0xF0}}, {0xC0, 2, {0x44, 0xA4}}, {0xC1, 1, {0x16}},
  {0xC3, 8, {0x7D, 0x07, 0x14, 0x06, 0xCF, 0x71, 0x72, 0x77}},
  {0xC4, 12, {0x00, 0x00, 0xA0, 0x79, 0x0B, 0x0A, 0x16, 0x79, 0x0B, 0x0A, 0x16, 0x82}},
  {0xC8, 32, {0x3F, 0x32, 0x29, 0x29, 0x27, 0x2B, 0x27, 0x28, 0x28, 0x26, 0x25, 0x17, 0x12, 0x0D, 0x04, 0x00,
              0x3F, 0x32, 0x29, 0x29, 0x27, 0x2B, 0x27, 0x28, 0x28, 0x26, 0x25, 0x17, 0x12, 0x0D, 0x04, 0x00}},
  {0xD0, 5, {0x04, 0x06, 0x6B, 0x0F, 0x00}}, {0xD7, 2, {0x00, 0x30}}, {0xE6, 1, {0x14}}, {0xDE, 1, {0x01}},
  {0xB7, 5, {0x03, 0x13, 0xEF, 0x35, 0x35}}, {0xC1, 3, {0x14, 0x15, 0xC0}}, {0xC2, 2, {0x06, 0x3A}},
  {0xC4, 2, {0x72, 0x12}}, {0xBE, 1, {0x00}}, {0xDE, 1, {0x02}}, {0xE5, 3, {0x00, 0x02, 0x00}},
  {0xE5, 3, {0x01, 0x02, 0x00}}, {0xDE, 1, {0x00}}, {0x35, 1, {0x00}}, {0xDE, 1, {0x02}},
  {0xE5, 3, {0x00, 0x02, 0x00}}, {0xDE, 1, {0x00}},
  {0x3A, 1, {0x55}},                         // 16-bit color
  {0x36, 1, {UPSIDE_DOWN ? 0xA0 : 0x60}},    // sideways
  {0x21, 0, {}},                             // this panel shows colors inverted unless told otherwise
};
constexpr int MARGIN = 34;       // the glass starts this many rows into the screen chip's memory
constexpr int STRIPE_ROWS = 20;  // pixels are sent in stripes: one is prepared while the last is sent

esp_lcd_panel_io_handle_t lcd;
uint16_t* stripes[2];
int stripe;

void command(int code, const void* data = nullptr, int count = 0) {
  ESP_ERROR_CHECK(esp_lcd_panel_io_tx_param(lcd, code, data, count));
}

void range(int code, int first, int last) {
  const uint8_t data[] = {uint8_t(first >> 8), uint8_t(first), uint8_t(last >> 8), uint8_t(last)};
  command(code, data, 4);  // also waits for the stripe before it to finish
}

void startLight() {
  ledc_timer_config_t timer = {};
  timer.speed_mode = LEDC_LOW_SPEED_MODE; timer.timer_num = LEDC_TIMER_0; timer.duty_resolution = LEDC_TIMER_10_BIT;
  timer.freq_hz = 5000; timer.clk_cfg = LEDC_AUTO_CLK;
  ESP_ERROR_CHECK(ledc_timer_config(&timer));
  ledc_channel_config_t channel = {};
  channel.speed_mode = LEDC_LOW_SPEED_MODE; channel.channel = LEDC_CHANNEL_0; channel.timer_sel = LEDC_TIMER_0;
  channel.gpio_num = LCD_LIGHT; channel.duty = 0;
  ESP_ERROR_CHECK(ledc_channel_config(&channel));
}

void startScreen() {
  const int bytes = SCREEN_W * STRIPE_ROWS * 2;
  for (uint16_t*& s : stripes) {
    s = static_cast<uint16_t*>(heap_caps_calloc(1, bytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
    ESP_ERROR_CHECK(s ? ESP_OK : ESP_ERR_NO_MEM);
  }
  spi_bus_config_t bus = {};
  bus.sclk_io_num = LCD_CLOCK; bus.mosi_io_num = LCD_DATA;
  bus.miso_io_num = bus.quadwp_io_num = bus.quadhd_io_num = -1;
  bus.max_transfer_sz = bytes;
  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));
  esp_lcd_panel_io_spi_config_t io = {};
  io.cs_gpio_num = LCD_CS; io.dc_gpio_num = LCD_DC; io.pclk_hz = 80 * 1000 * 1000;
  io.trans_queue_depth = 4; io.lcd_cmd_bits = 8; io.lcd_param_bits = 8;
  ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &io, &lcd));

  gpio_set_level(LCD_RESET, 0); wait(10);
  gpio_set_level(LCD_RESET, 1); wait(120);  // after a restart without unplugging, a shorter wait can leave the screen blank
  command(0x11); wait(120);  // wake up
  for (const Command& c : STARTUP) command(c.code, c.data, c.count);
  static const uint16_t black[SCREEN_W] = {};
  for (int y = 0; y < SCREEN_H; y++) board_draw(0, y, SCREEN_W, 1, black);
  command(0x29);  // screen on
}

// ---- Touch and motion, read 100 times a second in the background so that quick taps and shakes aren't missed ----

constexpr float COUNTS_PER_G = 8192;  // at the 4 g setting
constexpr int LETTING_GO = 3;         // empty readings in a row before a finger counts as lifted

i2c_master_dev_handle_t touchChip, motionChip;
portMUX_TYPE guard = portMUX_INITIALIZER_UNLOCKED;
Touch finger, changes[8];  // where the finger is now, and presses and lifts the firmware hasn't seen yet
int waiting;
Motion motion = {0, 0, 1};  // the strongest since the firmware last asked
bool motionSeen = true;

float strength(const Motion& m) { return fabsf(sqrtf(m.x * m.x + m.y * m.y + m.z * m.z) - 1); }

bool findFinger(int& x, int& y) {
  uint8_t from = 0x01, d[14] = {};
  if (i2c_master_transmit(touchChip, &from, 1, 20) != ESP_OK) return false;
  if (i2c_master_receive(touchChip, d, sizeof d, 20) != ESP_OK) return false;
  int fingers = d[1] & 0x0F;
  if (fingers < 1 || fingers > 2) return false;
  int across = (d[2] & 0x0F) << 8 | d[3], along = (d[4] & 0x0F) << 8 | d[5];  // measured with the board upright
  if (across >= SCREEN_H || along >= SCREEN_W) return false;
  x = UPSIDE_DOWN ? SCREEN_W - 1 - along : along;
  y = UPSIDE_DOWN ? SCREEN_H - 1 - across : across;
  return true;
}

void readFinger() {
  static int empty;
  Touch f = finger;  // only this task changes it
  if (findFinger(f.x, f.y)) { f.down = true; empty = 0; }
  else if (f.down && ++empty >= LETTING_GO) f.down = false;
  taskENTER_CRITICAL(&guard);
  if (f.down != finger.down && waiting < 8) changes[waiting++] = f;
  finger = f;
  taskEXIT_CRITICAL(&guard);
}

void readMotion() {
  uint8_t from = 0x35, d[6];
  if (!motionChip || i2c_master_transmit_receive(motionChip, &from, 1, d, sizeof d, 20) != ESP_OK) return;
  auto g = [&](int i) { return int16_t(d[i] | d[i + 1] << 8) / COUNTS_PER_G; };
  Motion m = {g(0), g(2), g(4)};
  bool stronger = strength(m) > strength(motion);
  taskENTER_CRITICAL(&guard);
  if (motionSeen || stronger) { motion = m; motionSeen = false; }
  taskEXIT_CRITICAL(&guard);
}

// ---- The USB cable. Log messages go out the same way, and it is read alongside the senses because the chip only holds 64 bytes ----

StreamBufferHandle_t heard;

void readCable() {
  char data[64];
  size_t room = xStreamBufferSpacesAvailable(heard);  // when it's full, the computer waits
  if (room > sizeof data) room = sizeof data;
  int n = room ? read(fileno(stdin), data, room) : 0;
  if (n > 0) xStreamBufferSend(heard, data, n, 0);
}

void senses(void*) {
  for (;;) { readFinger(); readMotion(); readCable(); wait(10); }
}

void startSenses() {
  esp_log_level_set("i2c.master", ESP_LOG_NONE);  // a chip that skips a reading isn't worth a message each time
  i2c_master_bus_config_t setup = {};
  setup.i2c_port = I2C_NUM_0; setup.sda_io_num = I2C_DATA; setup.scl_io_num = I2C_CLOCK;
  setup.clk_source = I2C_CLK_SRC_DEFAULT; setup.glitch_ignore_cnt = 7; setup.flags.enable_internal_pullup = 1;
  i2c_master_bus_handle_t bus;
  ESP_ERROR_CHECK(i2c_new_master_bus(&setup, &bus));
  i2c_device_config_t chip = {};
  chip.dev_addr_length = I2C_ADDR_BIT_LEN_7; chip.scl_speed_hz = 400000;
  chip.device_address = TOUCH_ADDRESS;
  ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &chip, &touchChip));
  chip.device_address = MOTION_ADDRESS;
  ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &chip, &motionChip));

  gpio_set_level(TOUCH_RESET, 0); wait(50);
  gpio_set_level(TOUCH_RESET, 1); wait(300);
  if (i2c_master_probe(bus, TOUCH_ADDRESS, 50) != ESP_OK) ESP_LOGW(TAG, "The touch chip isn't answering");

  uint8_t who = 0x00, id = 0;
  if (i2c_master_transmit_receive(motionChip, &who, 1, &id, 1, 50) == ESP_OK && id == 0x05) {
    const uint8_t setup[][2] = {{0x60, 0xB0}, {0x02, 0x40}, {0x03, 0x15}, {0x08, 0x01}};  // reset, then 4 g, 250 a second
    for (auto& pair : setup) {
      if (i2c_master_transmit(motionChip, pair, 2, 50) != ESP_OK) ESP_LOGW(TAG, "The motion chip refused a setting");
      wait(15);
    }
  } else {
    ESP_LOGW(TAG, "The motion chip isn't answering, so shaking won't do anything");
    motionChip = nullptr;
  }
  heard = xStreamBufferCreate(1024, 1);
  ESP_ERROR_CHECK(heard ? ESP_OK : ESP_ERR_NO_MEM);
  ESP_ERROR_CHECK(xTaskCreate(senses, "senses", 4096, nullptr, 5, nullptr) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}

// ---- Memory that survives unplugging ----

nvs_handle_t flash;
bool flashReady;

void startFlash() {
  esp_err_t e = nvs_flash_init();
  if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    e = nvs_flash_init();
  }
  flashReady = e == ESP_OK && nvs_open("buddy", NVS_READWRITE, &flash) == ESP_OK;
  if (!flashReady) ESP_LOGW(TAG, "Nothing will be remembered: %s", esp_err_to_name(e));
}
}  // namespace

uint32_t board_millis() { return uint32_t(esp_timer_get_time() / 1000); }
void board_sleep(uint32_t ms) { wait(ms); }
uint32_t board_random() { return esp_random(); }
int board_usb_read(char* data, int size) { return xStreamBufferReceive(heard, data, size, 0); }
void board_usb_write(const char* text) { fputs(text, stdout); fflush(stdout); }
void board_log(const char* text) { ESP_LOGI(TAG, "%s", text); }

void board_draw(int x, int y, int w, int h, const uint16_t* pixels) {
  const int most = SCREEN_W * STRIPE_ROWS / w;
  for (int done = 0; done < h; done += most) {
    int rows = h - done < most ? h - done : most;
    uint16_t* out = stripes[stripe];
    for (int i = 0, n = w * rows; i < n; i++) out[i] = __builtin_bswap16(*pixels++);  // the screen wants the high byte first
    range(0x2A, x, x + w - 1);
    range(0x2B, MARGIN + y + done, MARGIN + y + done + rows - 1);
    ESP_ERROR_CHECK(esp_lcd_panel_io_tx_color(lcd, 0x2C, out, w * rows * 2));
    stripe = !stripe;
  }
}

void board_backlight(int percent) {
  percent = percent < 0 ? 0 : percent > 100 ? 100 : percent;
  ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, percent * 1023 / 100));
  ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0));
}

Touch board_touch() {
  taskENTER_CRITICAL(&guard);
  Touch t = finger;
  if (waiting) {
    t = changes[0];
    memmove(changes, changes + 1, --waiting * sizeof *changes);
  }
  taskEXIT_CRITICAL(&guard);
  return t;
}

Motion board_motion() {
  taskENTER_CRITICAL(&guard);
  Motion m = motion;
  motionSeen = true;
  taskEXIT_CRITICAL(&guard);
  return m;
}

int board_load(const char* key, void* data, int size) {
  size_t n = size;
  return flashReady && nvs_get_blob(flash, key, data, &n) == ESP_OK ? int(n) : 0;
}

bool board_save(const char* key, const void* data, int size) {
  return flashReady && nvs_set_blob(flash, key, data, size) == ESP_OK && nvs_commit(flash) == ESP_OK;
}

extern "C" void app_main() {
  gpio_config_t resets = {};
  resets.pin_bit_mask = 1ULL << LCD_RESET | 1ULL << TOUCH_RESET;
  resets.mode = GPIO_MODE_OUTPUT;
  ESP_ERROR_CHECK(gpio_config(&resets));
  startLight();
  startFlash();
  startScreen();
  startSenses();
  app_setup();

  uint32_t frames = 0, slowest = 0, busy = 0, since = board_millis();
  for (;;) {
    uint32_t start = board_millis();
    app_loop();
    uint32_t took = board_millis() - start;
    frames++; busy += took;
    if (took > slowest) slowest = took;
    if (start - since >= 10000) {
      ESP_LOGI(TAG, "%u pictures a second. Each takes %u ms, the slowest %u ms. %u KB of memory free",
               unsigned(frames * 1000 / (start - since)), unsigned(busy / frames), unsigned(slowest),
               unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024));
      frames = slowest = busy = 0; since = start;
    }
    wait(took < FRAME_MS ? FRAME_MS - took : 1);  // always rests a moment, or the chip's watchdog complains
  }
}
