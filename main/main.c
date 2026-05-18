// main.c - RoboEyes ESP-IDF puro para OLED SSD1306 128x64
// XIAO ESP32S3
// SDA = GPIO5
// SCL = GPIO6

/*
===============================================================
RoboEyes ESP-IDF Pure
===============================================================

Author:
Arthur Perini

Project:
ESP-IDF implementation of animated robotic eyes for SSD1306 OLED displays.

Description:
This project is a fully standalone ESP-IDF implementation inspired by
the FluxGarage RoboEyes project, redesigned to work natively on ESP32
without Arduino, Adafruit libraries or LVGL.

The goal is to provide:
- Smooth animated robotic eyes
- Emotional expressions
- Individual eye control
- Blink engine
- Idle movement engine
- Curiosity mode
- Flicker effects
- Cyclops mode
- Mood system
- Lightweight framebuffer rendering
- Pure ESP-IDF compatibility

Hardware:
- ESP32 / ESP32-S3
- SSD1306 128x64 OLED
- I2C interface

Tested on:
- Seeed Studio XIAO ESP32S3

Pinout:
SDA -> GPIO5
SCL -> GPIO6

Inspired by:
https://github.com/FluxGarage/RoboEyes

Important:
This is NOT a port of the original library.
This project was rewritten from scratch for ESP-IDF architecture.

License:
MIT License

===============================================================
*/

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_random.h"

static const char *TAG = "ROBO_EYES";

#define OLED_WIDTH   128
#define OLED_HEIGHT  64
#define OLED_ADDR    0x3C

#define I2C_PORT     I2C_NUM_0
#define I2C_SDA      5
#define I2C_SCL      6
#define I2C_FREQ     400000

#define DEFAULT 0
#define TIRED   1
#define ANGRY   2
#define HAPPY   3

#define CENTER  0
#define N       1
#define NE      2
#define E       3
#define SE      4
#define S       5
#define SW      6
#define W       7
#define NW      8

static i2c_master_bus_handle_t bus_handle;
static i2c_master_dev_handle_t oled;
static uint8_t fb[OLED_WIDTH * OLED_HEIGHT / 8];

typedef struct {
    int screen_w;
    int screen_h;
    int fps_ms;

    int eyeL_w_def, eyeR_w_def;
    int eyeL_h_def, eyeR_h_def;
    int eyeL_w, eyeR_w;
    int eyeL_h, eyeR_h;
    int eyeL_w_next, eyeR_w_next;
    int eyeL_h_next, eyeR_h_next;

    int eyeL_r, eyeR_r;
    int eyeL_r_next, eyeR_r_next;

    int space_def;
    int space;
    int space_next;

    int eyeL_x, eyeL_y;
    int eyeR_x, eyeR_y;
    int eyeL_x_next, eyeL_y_next;
    int eyeR_x_next, eyeR_y_next;

    bool eyeL_open;
    bool eyeR_open;

    bool tired;
    bool angry;
    bool happy;
    bool curious;
    bool cyclops;

    bool autoblinker;
    int blink_interval_ms;
    int blink_variation_ms;
    int blink_timer_ms;

    bool idle;
    int idle_interval_ms;
    int idle_variation_ms;
    int idle_timer_ms;

    bool h_flicker;
    bool h_flicker_alt;
    int h_flicker_amp;

    bool v_flicker;
    bool v_flicker_alt;
    int v_flicker_amp;

    bool confused;
    int confused_timer_ms;
    bool laugh;
    int laugh_timer_ms;

    int eyelid_tired;
    int eyelid_angry;
    int eyelid_happy;

    bool sweat;
} RoboEyes;

static RoboEyes eyes;

// ================= OLED =================

static esp_err_t oled_cmd(uint8_t cmd) {
    uint8_t data[2] = {0x00, cmd};
    return i2c_master_transmit(oled, data, sizeof(data), -1);
}

static esp_err_t oled_data(uint8_t *data, size_t len) {
    uint8_t buffer[129];
    if (len > 128) return ESP_FAIL;
    buffer[0] = 0x40;
    memcpy(&buffer[1], data, len);
    return i2c_master_transmit(oled, buffer, len + 1, -1);
}

static void oled_init(void) {
    oled_cmd(0xAE);
    oled_cmd(0x20); oled_cmd(0x00);
    oled_cmd(0xB0);
    oled_cmd(0xC8);
    oled_cmd(0x00); oled_cmd(0x10);
    oled_cmd(0x40);
    oled_cmd(0x81); oled_cmd(0xFF);
    oled_cmd(0xA1);
    oled_cmd(0xA6);
    oled_cmd(0xA8); oled_cmd(0x3F);
    oled_cmd(0xA4);
    oled_cmd(0xD3); oled_cmd(0x00);
    oled_cmd(0xD5); oled_cmd(0xF0);
    oled_cmd(0xD9); oled_cmd(0x22);
    oled_cmd(0xDA); oled_cmd(0x12);
    oled_cmd(0xDB); oled_cmd(0x20);
    oled_cmd(0x8D); oled_cmd(0x14);
    oled_cmd(0xAF);
}

static void oled_show(void) {
    for (int page = 0; page < 8; page++) {
        oled_cmd(0xB0 + page);
        oled_cmd(0x00);
        oled_cmd(0x10);
        oled_data(&fb[OLED_WIDTH * page], OLED_WIDTH);
    }
}

// ================= DRAW =================

static void clear_fb(void) {
    memset(fb, 0, sizeof(fb));
}

static void pixel(int x, int y, int color) {
    if (x < 0 || x >= OLED_WIDTH || y < 0 || y >= OLED_HEIGHT) return;
    int idx = x + (y / 8) * OLED_WIDTH;
    if (color) fb[idx] |= (1 << (y % 8));
    else fb[idx] &= ~(1 << (y % 8));
}

static void fill_rect(int x, int y, int w, int h, int color) {
    for (int yy = y; yy < y + h; yy++)
        for (int xx = x; xx < x + w; xx++)
            pixel(xx, yy, color);
}

static void fill_circle(int cx, int cy, int r, int color) {
    for (int y = -r; y <= r; y++)
        for (int x = -r; x <= r; x++)
            if (x*x + y*y <= r*r)
                pixel(cx + x, cy + y, color);
}

static void fill_round_rect(int x, int y, int w, int h, int r, int color) {
    if (w <= 0 || h <= 0) return;
    if (r < 0) r = 0;
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;

    fill_rect(x + r, y, w - 2*r, h, color);
    fill_rect(x, y + r, r, h - 2*r, color);
    fill_rect(x + w - r, y + r, r, h - 2*r, color);

    fill_circle(x + r, y + r, r, color);
    fill_circle(x + w - r - 1, y + r, r, color);
    fill_circle(x + r, y + h - r - 1, r, color);
    fill_circle(x + w - r - 1, y + h - r - 1, r, color);
}

static void fill_triangle(int x0, int y0, int x1, int y1, int x2, int y2, int color) {
    int minX = x0, maxX = x0, minY = y0, maxY = y0;
    if (x1 < minX) minX = x1; 
    if (x2 < minX) minX = x2;

    if (x1 > maxX) maxX = x1; 
    if (x2 > maxX) maxX = x2;

    if (y1 < minY) minY = y1; 
    if (y2 < minY) minY = y2;

    if (y1 > maxY) maxY = y1; 
    if (y2 > maxY) maxY = y2;

    int area = (x1-x0)*(y2-y0) - (x2-x0)*(y1-y0);
    if (area == 0) return;

    for (int y = minY; y <= maxY; y++) {
        for (int x = minX; x <= maxX; x++) {
            int w0 = (x1-x0)*(y-y0) - (y1-y0)*(x-x0);
            int w1 = (x2-x1)*(y-y1) - (y2-y1)*(x-x1);
            int w2 = (x0-x2)*(y-y2) - (y0-y2)*(x-x2);
            if ((w0 >= 0 && w1 >= 0 && w2 >= 0) ||
                (w0 <= 0 && w1 <= 0 && w2 <= 0)) {
                pixel(x, y, color);
            }
        }
    }
}

// ================= HELPERS =================

static int rnd_range(int max) {
    if (max <= 0) return 0;
    return esp_random() % max;
}

static int tween(int current, int target) {
    return (current + target) / 2;
}

static int constraint_x(void) {
    return eyes.screen_w - eyes.eyeL_w - eyes.space - eyes.eyeR_w;
}

static int constraint_y(void) {
    return eyes.screen_h - eyes.eyeL_h_def;
}

// ================= API =================

static void eyes_begin(int w, int h, int fps) {
    memset(&eyes, 0, sizeof(eyes));

    eyes.screen_w = w;
    eyes.screen_h = h;
    eyes.fps_ms = 1000 / fps;

    eyes.eyeL_w_def = 36;
    eyes.eyeR_w_def = 36;
    eyes.eyeL_h_def = 36;
    eyes.eyeR_h_def = 36;

    eyes.eyeL_w = 36;
    eyes.eyeR_w = 36;
    eyes.eyeL_h = 1;
    eyes.eyeR_h = 1;

    eyes.eyeL_w_next = 36;
    eyes.eyeR_w_next = 36;
    eyes.eyeL_h_next = 36;
    eyes.eyeR_h_next = 36;

    eyes.eyeL_r = 8;
    eyes.eyeR_r = 8;
    eyes.eyeL_r_next = 8;
    eyes.eyeR_r_next = 8;

    eyes.space_def = 10;
    eyes.space = 10;
    eyes.space_next = 10;

    eyes.eyeL_x = (w - 36 - 10 - 36) / 2;
    eyes.eyeL_y = (h - 36) / 2;
    eyes.eyeR_x = eyes.eyeL_x + 36 + 10;
    eyes.eyeR_y = eyes.eyeL_y;

    eyes.eyeL_x_next = eyes.eyeL_x;
    eyes.eyeL_y_next = eyes.eyeL_y;
    eyes.eyeR_x_next = eyes.eyeR_x;
    eyes.eyeR_y_next = eyes.eyeR_y;

    eyes.eyeL_open = true;
    eyes.eyeR_open = true;

    eyes.autoblinker = true;
    eyes.blink_interval_ms = 3000;
    eyes.blink_variation_ms = 2000;

    eyes.idle = true;
    eyes.idle_interval_ms = 2000;
    eyes.idle_variation_ms = 2000;
}

static void eyes_set_width(int left, int right) {
    eyes.eyeL_w_next = left;
    eyes.eyeR_w_next = right;
    eyes.eyeL_w_def = left;
    eyes.eyeR_w_def = right;
}

static void eyes_set_height(int left, int right) {
    eyes.eyeL_h_next = left;
    eyes.eyeR_h_next = right;
    eyes.eyeL_h_def = left;
    eyes.eyeR_h_def = right;
}

static void eyes_set_border_radius(int left, int right) {
    eyes.eyeL_r_next = left;
    eyes.eyeR_r_next = right;
}

static void eyes_set_space_between(int space) {
    eyes.space_next = space;
    eyes.space_def = space;
}

static void eyes_set_mood(int mood) {
    eyes.tired = false;
    eyes.angry = false;
    eyes.happy = false;

    if (mood == TIRED) eyes.tired = true;
    else if (mood == ANGRY) eyes.angry = true;
    else if (mood == HAPPY) eyes.happy = true;
}

static void eyes_set_curiosity(bool on) {
    eyes.curious = on;
}

__attribute__((unused))
static void eyes_set_cyclops(bool on) {
    eyes.cyclops = on;
}

static void eyes_set_autoblinker(bool on, int interval_s, int variation_s) {
    eyes.autoblinker = on;
    eyes.blink_interval_ms = interval_s * 1000;
    eyes.blink_variation_ms = variation_s * 1000;
}

static void eyes_set_idle_mode(bool on, int interval_s, int variation_s) {
    eyes.idle = on;
    eyes.idle_interval_ms = interval_s * 1000;
    eyes.idle_variation_ms = variation_s * 1000;
}

static void eyes_set_h_flicker(bool on, int amp) {
    eyes.h_flicker = on;
    eyes.h_flicker_amp = amp;
}

static void eyes_set_v_flicker(bool on, int amp) {
    eyes.v_flicker = on;
    eyes.v_flicker_amp = amp;
}

static void eyes_set_sweat(bool on) {
    eyes.sweat = on;
}

static void eyes_close(bool left, bool right) {
    if (left) {
        eyes.eyeL_h_next = 1;
        eyes.eyeL_open = false;
    }
    if (right) {
        eyes.eyeR_h_next = 1;
        eyes.eyeR_open = false;
    }
}

static void eyes_open(bool left, bool right) {
    if (left) eyes.eyeL_open = true;
    if (right) eyes.eyeR_open = true;
}

static void eyes_blink(bool left, bool right) {
    eyes_close(left, right);
    eyes_open(left, right);
}

static void eyes_anim_confused(void) {
    eyes.confused = true;
    eyes.confused_timer_ms = 500;
}

static void eyes_anim_laugh(void) {
    eyes.laugh = true;
    eyes.laugh_timer_ms = 500;
}

static void eyes_set_position(int pos) {
    int max_x = constraint_x();
    int max_y = constraint_y();

    switch (pos) {
        case N:  eyes.eyeL_x_next = max_x / 2; eyes.eyeL_y_next = 0; break;
        case NE: eyes.eyeL_x_next = max_x; eyes.eyeL_y_next = 0; break;
        case E:  eyes.eyeL_x_next = max_x; eyes.eyeL_y_next = max_y / 2; break;
        case SE: eyes.eyeL_x_next = max_x; eyes.eyeL_y_next = max_y; break;
        case S:  eyes.eyeL_x_next = max_x / 2; eyes.eyeL_y_next = max_y; break;
        case SW: eyes.eyeL_x_next = 0; eyes.eyeL_y_next = max_y; break;
        case W:  eyes.eyeL_x_next = 0; eyes.eyeL_y_next = max_y / 2; break;
        case NW: eyes.eyeL_x_next = 0; eyes.eyeL_y_next = 0; break;
        default: eyes.eyeL_x_next = max_x / 2; eyes.eyeL_y_next = max_y / 2; break;
    }
}

// controle individual extra
static void eyes_set_left_size(int w, int h) {
    eyes.eyeL_w_next = w;
    eyes.eyeL_h_next = h;
}

static void eyes_set_right_size(int w, int h) {
    eyes.eyeR_w_next = w;
    eyes.eyeR_h_next = h;
}

__attribute__((unused))
static void eyes_set_left_position(int x, int y) {
    eyes.eyeL_x_next = x;
    eyes.eyeL_y_next = y;
}

__attribute__((unused))
static void eyes_set_right_position(int x, int y) {
    eyes.eyeR_x_next = x;
    eyes.eyeR_y_next = y;
}

// ================= ENGINE =================

static void eyes_draw(void) {
    int l_h_offset = 0;
    int r_h_offset = 0;

    if (eyes.curious) {
        if (eyes.eyeL_x_next <= 10) l_h_offset = 8;
        if (eyes.eyeR_x_next >= OLED_WIDTH - eyes.eyeR_w - 10) r_h_offset = 8;
    }

    eyes.eyeL_h = tween(eyes.eyeL_h, eyes.eyeL_h_next + l_h_offset);
    eyes.eyeR_h = tween(eyes.eyeR_h, eyes.eyeR_h_next + r_h_offset);

    if (eyes.eyeL_open && eyes.eyeL_h <= 2 + l_h_offset) eyes.eyeL_h_next = eyes.eyeL_h_def;
    if (eyes.eyeR_open && eyes.eyeR_h <= 2 + r_h_offset) eyes.eyeR_h_next = eyes.eyeR_h_def;

    eyes.eyeL_w = tween(eyes.eyeL_w, eyes.eyeL_w_next);
    eyes.eyeR_w = tween(eyes.eyeR_w, eyes.eyeR_w_next);
    eyes.space = tween(eyes.space, eyes.space_next);

    eyes.eyeL_x = tween(eyes.eyeL_x, eyes.eyeL_x_next);
    eyes.eyeL_y = tween(eyes.eyeL_y, eyes.eyeL_y_next);

    if (!eyes.cyclops) {
        eyes.eyeR_x_next = eyes.eyeL_x_next + eyes.eyeL_w + eyes.space;
        eyes.eyeR_y_next = eyes.eyeL_y_next;
    }

    eyes.eyeR_x = tween(eyes.eyeR_x, eyes.eyeR_x_next);
    eyes.eyeR_y = tween(eyes.eyeR_y, eyes.eyeR_y_next);

    eyes.eyeL_r = tween(eyes.eyeL_r, eyes.eyeL_r_next);
    eyes.eyeR_r = tween(eyes.eyeR_r, eyes.eyeR_r_next);

    int lx = eyes.eyeL_x;
    int ly = eyes.eyeL_y;
    int rx = eyes.eyeR_x;
    int ry = eyes.eyeR_y;

    if (eyes.h_flicker) {
        int amp = eyes.h_flicker_alt ? eyes.h_flicker_amp : -eyes.h_flicker_amp;
        lx += amp; rx += amp;
        eyes.h_flicker_alt = !eyes.h_flicker_alt;
    }

    if (eyes.v_flicker) {
        int amp = eyes.v_flicker_alt ? eyes.v_flicker_amp : -eyes.v_flicker_amp;
        ly += amp; ry += amp;
        eyes.v_flicker_alt = !eyes.v_flicker_alt;
    }

    clear_fb();

    fill_round_rect(lx, ly, eyes.eyeL_w, eyes.eyeL_h, eyes.eyeL_r, 1);

    if (!eyes.cyclops) {
        fill_round_rect(rx, ry, eyes.eyeR_w, eyes.eyeR_h, eyes.eyeR_r, 1);
    }

    if (eyes.tired) {
        int eh = eyes.eyeL_h / 2;
        fill_triangle(lx, ly - 1, lx + eyes.eyeL_w, ly - 1, lx, ly + eh, 0);
        if (!eyes.cyclops)
            fill_triangle(rx, ry - 1, rx + eyes.eyeR_w, ry - 1, rx + eyes.eyeR_w, ry + eh, 0);
    }

    if (eyes.angry) {
        int eh = eyes.eyeL_h / 2;
        fill_triangle(lx, ly - 1, lx + eyes.eyeL_w, ly - 1, lx + eyes.eyeL_w, ly + eh, 0);
        if (!eyes.cyclops)
            fill_triangle(rx, ry - 1, rx + eyes.eyeR_w, ry - 1, rx, ry + eh, 0);
    }

    if (eyes.happy) {
        int off = eyes.eyeL_h / 2;
        fill_round_rect(lx - 1, ly + eyes.eyeL_h - off, eyes.eyeL_w + 2, eyes.eyeL_h_def, eyes.eyeL_r, 0);
        if (!eyes.cyclops)
            fill_round_rect(rx - 1, ry + eyes.eyeR_h - off, eyes.eyeR_w + 2, eyes.eyeR_h_def, eyes.eyeR_r, 0);
    }

    if (eyes.sweat) {
        fill_round_rect(8, 6, 4, 9, 2, 1);
        fill_round_rect(116, 7, 4, 8, 2, 1);
    }

    oled_show();
}

static void eyes_update(int dt_ms) {
    eyes.blink_timer_ms += dt_ms;
    eyes.idle_timer_ms += dt_ms;

    if (eyes.autoblinker) {
        int target = eyes.blink_interval_ms + rnd_range(eyes.blink_variation_ms + 1);
        if (eyes.blink_timer_ms >= target) {
            eyes_blink(true, true);
            eyes.blink_timer_ms = 0;
        }
    }

    if (eyes.idle) {
        int target = eyes.idle_interval_ms + rnd_range(eyes.idle_variation_ms + 1);
        if (eyes.idle_timer_ms >= target) {
            eyes_set_position(rnd_range(9));
            eyes.idle_timer_ms = 0;
        }
    }

    if (eyes.confused) {
        eyes_set_h_flicker(true, 8);
        eyes.confused_timer_ms -= dt_ms;
        if (eyes.confused_timer_ms <= 0) {
            eyes_set_h_flicker(false, 0);
            eyes.confused = false;
        }
    }

    if (eyes.laugh) {
        eyes_set_v_flicker(true, 5);
        eyes.laugh_timer_ms -= dt_ms;
        if (eyes.laugh_timer_ms <= 0) {
            eyes_set_v_flicker(false, 0);
            eyes.laugh = false;
        }
    }

    eyes_draw();
}

// ================= DEMO =================

static void eyes_demo_task(void *arg) {
    int dt = 30;

    eyes_set_autoblinker(true, 3, 2);
    eyes_set_idle_mode(true, 2, 2);
    eyes_set_curiosity(true);

    while (1) {
        eyes_set_mood(DEFAULT);
        for (int i = 0; i < 120; i++) {
            eyes_update(dt);
            vTaskDelay(pdMS_TO_TICKS(dt));
        }

        eyes_set_mood(HAPPY);
        eyes_anim_laugh();
        for (int i = 0; i < 100; i++) {
            eyes_update(dt);
            vTaskDelay(pdMS_TO_TICKS(dt));
        }

        eyes_set_mood(ANGRY);
        eyes_anim_confused();
        for (int i = 0; i < 100; i++) {
            eyes_update(dt);
            vTaskDelay(pdMS_TO_TICKS(dt));
        }

        eyes_set_mood(TIRED);
        eyes_set_sweat(true);
        for (int i = 0; i < 100; i++) {
            eyes_update(dt);
            vTaskDelay(pdMS_TO_TICKS(dt));
        }
        eyes_set_sweat(false);

        // Exemplo de controle individual
        eyes_set_mood(DEFAULT);
        eyes_set_idle_mode(false, 0, 0);
        eyes_set_left_size(44, 36);
        eyes_set_right_size(24, 28);
        eyes_set_space_between(4);
        eyes_set_position(CENTER);
        for (int i = 0; i < 80; i++) {
            eyes_update(dt);
            vTaskDelay(pdMS_TO_TICKS(dt));
        }

        eyes_blink(true, false);
        for (int i = 0; i < 40; i++) {
            eyes_update(dt);
            vTaskDelay(pdMS_TO_TICKS(dt));
        }

        eyes_set_width(36, 36);
        eyes_set_height(36, 36);
        eyes_set_space_between(10);
        eyes_set_idle_mode(true, 2, 2);
    }
}

// ================= MAIN =================

void app_main(void) {
    ESP_LOGI(TAG, "Starting RoboEyes ESP-IDF");

    i2c_master_bus_config_t bus_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_PORT,
        .sda_io_num = I2C_SDA,
        .scl_io_num = I2C_SCL,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus_handle));

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = OLED_ADDR,
        .scl_speed_hz = I2C_FREQ,
    };

    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus_handle, &dev_cfg, &oled));

    oled_init();
    clear_fb();
    oled_show();

    eyes_begin(128, 64, 50);

    eyes_set_width(36, 36);
    eyes_set_height(36, 36);
    eyes_set_border_radius(8, 8);
    eyes_set_space_between(10);
    eyes_set_mood(DEFAULT);

    xTaskCreate(
        eyes_demo_task,
        "eyes_demo_task",
        8192,
        NULL,
        5,
        NULL
    );
}