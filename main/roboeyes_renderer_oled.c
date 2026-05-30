#include "roboeyes_renderer_oled.h"

#include <string.h>
#include "driver/i2c_master.h"
#include "esp_log.h"

static const char *TAG = "ROBO_EYES_RENDER";

#define OLED_WIDTH   128
#define OLED_HEIGHT  64
#define OLED_ADDR    0x3C

#define I2C_PORT     I2C_NUM_0
#define I2C_SDA      5
#define I2C_SCL      6
#define I2C_FREQ     400000

static i2c_master_bus_handle_t bus_handle;
static i2c_master_dev_handle_t oled;
static uint8_t fb[OLED_WIDTH * OLED_HEIGHT / 8];

static esp_err_t oled_cmd(uint8_t cmd) {
    uint8_t data[2] = {0x00, cmd};
    return i2c_master_transmit(oled, data, sizeof(data), -1);
}

static esp_err_t oled_data(const uint8_t *data, size_t len) {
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
    for (int yy = y; yy < y + h; yy++) {
        for (int xx = x; xx < x + w; xx++) {
            pixel(xx, yy, color);
        }
    }
}

static void fill_circle(int cx, int cy, int r, int color) {
    for (int y = -r; y <= r; y++) {
        for (int x = -r; x <= r; x++) {
            if (x*x + y*y <= r*r) {
                pixel(cx + x, cy + y, color);
            }
        }
    }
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
            if ((w0 >= 0 && w1 >= 0 && w2 >= 0) || (w0 <= 0 && w1 <= 0 && w2 <= 0)) {
                pixel(x, y, color);
            }
        }
    }
}

static void oled_show(void) {
    for (int page = 0; page < 8; page++) {
        oled_cmd(0xB0 + page);
        oled_cmd(0x00);
        oled_cmd(0x10);
        oled_data(&fb[OLED_WIDTH * page], OLED_WIDTH);
    }
}

esp_err_t roboeyes_renderer_init(void) {
    i2c_master_bus_config_t bus_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_PORT,
        .sda_io_num = I2C_SDA,
        .scl_io_num = I2C_SCL,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    esp_err_t err = i2c_new_master_bus(&bus_config, &bus_handle);
    if (err != ESP_OK) return err;

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = OLED_ADDR,
        .scl_speed_hz = I2C_FREQ,
    };

    err = i2c_master_bus_add_device(bus_handle, &dev_cfg, &oled);
    if (err != ESP_OK) return err;

    oled_init();
    clear_fb();
    oled_show();

    ESP_LOGI(TAG, "OLED renderer initialized");
    return ESP_OK;
}

void roboeyes_renderer_present(const RoboEyes *eyes) {
    if (!eyes) return;

    clear_fb();

    int lx = eyes->draw_eyeL_x;
    int ly = eyes->draw_eyeL_y;
    int rx = eyes->draw_eyeR_x;
    int ry = eyes->draw_eyeR_y;

    fill_round_rect(lx, ly, eyes->eyeL_w, eyes->eyeL_h, eyes->eyeL_r, 1);

    if (!eyes->cyclops) {
        fill_round_rect(rx, ry, eyes->eyeR_w, eyes->eyeR_h, eyes->eyeR_r, 1);
    }

    if (eyes->tired) {
        int eh = eyes->eyeL_h / 2;
        fill_triangle(lx, ly - 1, lx + eyes->eyeL_w, ly - 1, lx, ly + eh, 0);
        if (!eyes->cyclops) {
            fill_triangle(rx, ry - 1, rx + eyes->eyeR_w, ry - 1, rx + eyes->eyeR_w, ry + eh, 0);
        }
    }

    if (eyes->angry) {
        int eh = eyes->eyeL_h / 2;
        fill_triangle(lx, ly - 1, lx + eyes->eyeL_w, ly - 1, lx + eyes->eyeL_w, ly + eh, 0);
        if (!eyes->cyclops) {
            fill_triangle(rx, ry - 1, rx + eyes->eyeR_w, ry - 1, rx, ry + eh, 0);
        }
    }

    if (eyes->happy) {
        int off = eyes->eyeL_h / 2;
        fill_round_rect(lx - 1, ly + eyes->eyeL_h - off, eyes->eyeL_w + 2, eyes->eyeL_h_def, eyes->eyeL_r, 0);
        if (!eyes->cyclops) {
            fill_round_rect(rx - 1, ry + eyes->eyeR_h - off, eyes->eyeR_w + 2, eyes->eyeR_h_def, eyes->eyeR_r, 0);
        }
    }

    if (eyes->sweat) {
        fill_round_rect(8, 6, 4, 9, 2, 1);
        fill_round_rect(116, 7, 4, 8, 2, 1);
    }

    oled_show();
}
