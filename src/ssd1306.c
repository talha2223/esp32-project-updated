/**
 * @file ssd1306.c
 * @brief SSD1306 / SSD1309 OLED driver for ESP32 (I2C)
 *        Optimised for 1.96" 128×64 module
 *
 * Uses a full-screen frame buffer (128×64÷8 = 1024 bytes) for
 * fast, flicker-free updates.
 */

#include "ssd1306.h"
#include "font8x8.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "SSD1306";

/* ─── Constants ─────────────────────────────────────────── */
#define I2C_PORT          I2C_NUM_0
#define I2C_FREQ_HZ       400000          /* 400 kHz fast mode */
#define I2C_TIMEOUT_MS    50
#define CTRL_CMD          0x00            /* Co=0, D/C#=0 */
#define CTRL_DATA         0x40            /* Co=0, D/C#=1 */

/* ─── Frame buffer ───────────────────────────────────────── */
/* Physical hardware is 128x64, even if logical orientation is 64x128 */
static uint8_t fb[128 * 64 / 8];


/* ─── Low-level helpers ──────────────────────────────────── */
static esp_err_t write_cmd(uint8_t cmd)
{
    i2c_cmd_handle_t h = i2c_cmd_link_create();
    i2c_master_start(h);
    i2c_master_write_byte(h, (SSD1306_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(h, CTRL_CMD, true);
    i2c_master_write_byte(h, cmd, true);
    i2c_master_stop(h);
    esp_err_t err = i2c_master_cmd_begin(I2C_PORT, h, pdMS_TO_TICKS(I2C_TIMEOUT_MS));
    i2c_cmd_link_delete(h);
    return err;
}


/* ─── Init ───────────────────────────────────────────────── */
esp_err_t ssd1306_init(uint8_t sda, uint8_t scl)
{
    /* Configure I2C master */
    i2c_config_t cfg = {
        .mode             = I2C_MODE_MASTER,
        .sda_io_num       = sda,
        .scl_io_num       = scl,
        .sda_pullup_en    = GPIO_PULLUP_ENABLE,
        .scl_pullup_en    = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_FREQ_HZ,
    };
    ESP_ERROR_CHECK(i2c_param_config(I2C_PORT, &cfg));
    ESP_ERROR_CHECK(i2c_driver_install(I2C_PORT, I2C_MODE_MASTER, 0, 0, 0));

    /* SSD1306 initialisation sequence */
    const uint8_t init_seq[] = {
        0xAE,       /* display off                  */
        0xD5, 0x80, /* clock divide / osc freq      */
        0xA8, 0x3F, /* multiplex ratio (64 lines)   */
        0xD3, 0x00, /* display offset = 0           */
        0x40,       /* start line = 0               */
        0x8D, 0x14, /* charge pump ON               */
        0x20, 0x00, /* horizontal addressing mode   */
        0xA1,       /* segment re-map (mirror)      */
        0xC8,       /* COM scan direction (flip)    */
        0xDA, 0x12, /* COM pin conf (128×64)        */
        0x81, 0xCF, /* contrast                     */
        0xD9, 0xF1, /* pre-charge period            */
        0xDB, 0x40, /* VCOMH deselect               */
        0xA4,       /* RAM display (not all-on)     */
        0xA6,       /* normal (non-inverted) display*/
        0xAF,       /* display on                   */
    };

    for (size_t i = 0; i < sizeof(init_seq); i++) {
        esp_err_t err = write_cmd(init_seq[i]);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Init cmd 0x%02X failed: %s", init_seq[i], esp_err_to_name(err));
            return err;
        }
    }

    memset(fb, 0x00, sizeof(fb));
    ESP_LOGI(TAG, "SSD1306 128×64 ready (SDA=%d SCL=%d)", sda, scl);
    return ESP_OK;
}

/* ─── Frame buffer ops ───────────────────────────────────── */
void ssd1306_clear(void) { memset(fb, 0x00, sizeof(fb)); }

void ssd1306_set_invert(bool invert)
{
    write_cmd(invert ? 0xA7 : 0xA6);
}

void ssd1306_draw_pixel(int x, int y, bool color)
{
    if (x < 0 || x >= SSD1306_WIDTH || y < 0 || y >= SSD1306_HEIGHT) return;

    int byte_idx  = x + (y / 8) * SSD1306_WIDTH;
    uint8_t bit   = 1u << (y % 8);
    
    if (color) fb[byte_idx] |=  bit;
    else        fb[byte_idx] &= ~bit;
}



void ssd1306_fill_rect(int x, int y, int w, int h, bool color)
{
    for (int row = y; row < y + h; row++)
        for (int col = x; col < x + w; col++)
            ssd1306_draw_pixel(col, row, color);
}

void ssd1306_draw_rect(int x, int y, int w, int h, bool color)
{
    for (int col = x; col < x + w; col++) {
        ssd1306_draw_pixel(col, y, color);
        ssd1306_draw_pixel(col, y + h - 1, color);
    }
    for (int row = y; row < y + h; row++) {
        ssd1306_draw_pixel(x, row, color);
        ssd1306_draw_pixel(x + w - 1, row, color);
    }
}

void ssd1306_draw_bitmap(int x, int y, const uint8_t *bitmap, int w, int h, bool color)
{
    int bytes_per_row = (w + 7) / 8;
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {
            bool bit = bitmap[j * bytes_per_row + (i / 8)] & (1 << (i % 8));
            // If color is true: 1=white, 0=black
            // If color is false: 0=white, 1=black (inverted)
            ssd1306_draw_pixel(x + i, y + j, color ? bit : !bit);
        }
    }
}

void ssd1306_fill_screen(bool color)
{
    memset(fb, color ? 0xFF : 0x00, sizeof(fb));
}

void ssd1306_draw_circle(int x0, int y0, int radius, bool color)
{
    int x = radius;
    int y = 0;
    int err = 0;

    while (x >= y) {
        ssd1306_draw_pixel(x0 + x, y0 + y, color);
        ssd1306_draw_pixel(x0 + y, y0 + x, color);
        ssd1306_draw_pixel(x0 - y, y0 + x, color);
        ssd1306_draw_pixel(x0 - x, y0 + y, color);
        ssd1306_draw_pixel(x0 - x, y0 - y, color);
        ssd1306_draw_pixel(x0 - y, y0 - x, color);
        ssd1306_draw_pixel(x0 + y, y0 - x, color);
        ssd1306_draw_pixel(x0 + x, y0 - y, color);

        if (err <= 0) {
            y += 1;
            err += 2 * y + 1;
        }
        if (err > 0) {
            x -= 1;
            err -= 2 * x + 1;
        }
    }
}

void ssd1306_draw_hline(int x, int y, int len)
{
    for (int i = 0; i < len; i++) ssd1306_draw_pixel(x + i, y, true);
}

void ssd1306_draw_vline(int x, int y, int len)
{
    for (int i = 0; i < len; i++) ssd1306_draw_pixel(x, y + i, true);
}

void ssd1306_draw_line(int x0, int y0, int x1, int y1, bool color)
{
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy, e2;

    while (1) {
        ssd1306_draw_pixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

/* ─── Text rendering ─────────────────────────────────────── */
void ssd1306_draw_string(int x, int y, const char *str, uint8_t size, bool color)
{
    if (!str) return;
    int cx = x;
    while (*str) {
        uint8_t c = (uint8_t)*str++;
        if (c < 32 || c > 126) c = '?';
        const uint8_t *glyph = font8x8_basic[c - 32];

        for (int row = 0; row < 8; row++) {
            uint8_t line = glyph[row];
            for (int col = 0; col < 8; col++) {
                if (line & (1u << col)) {
                    if (size == 1) {
                        ssd1306_draw_pixel(cx + col, y + row, color);
                    } else {
                        ssd1306_fill_rect(cx + col * size, y + row * size, size, size, color);
                    }
                } else if (!color) {
                    if (size == 1) {
                        ssd1306_draw_pixel(cx + col, y + row, !color);
                    } else {
                        ssd1306_fill_rect(cx + col * size, y + row * size, size, size, !color);
                    }
                }
            }
        }
        cx += 8 * size;
        if (cx >= SSD1306_WIDTH) break;
    }
}

/* ─── Push frame buffer to display ──────────────────────── */
void ssd1306_display(void)
{
    write_cmd(0x21); write_cmd(0x00); write_cmd(0x7F); /* col  0-127 */
    write_cmd(0x22); write_cmd(0x00); write_cmd(0x07); /* page 0-  7 */

    /* Send all 1024 bytes of frame buffer (physical layout) */
    i2c_cmd_handle_t h = i2c_cmd_link_create();
    i2c_master_start(h);
    i2c_master_write_byte(h, (SSD1306_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(h, CTRL_DATA, true);
    i2c_master_write(h, fb, sizeof(fb), true);
    i2c_master_stop(h);
    i2c_master_cmd_begin(I2C_PORT, h, pdMS_TO_TICKS(I2C_TIMEOUT_MS * 5));
    i2c_cmd_link_delete(h);
}

