#ifndef _SSD1306_H_
#define _SSD1306_H_

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

/* ── Display geometry (1.96" / 0.96" SSD1306 128×64) ─────── */
#define SSD1306_I2C_ADDR  0x3C
#define SSD1306_WIDTH     128
#define SSD1306_HEIGHT     64



/* ── Core API ────────────────────────────────────────────── */

/**
 * @brief Initialise the SSD1306 over I2C.
 * @param sda  GPIO number for SDA (default: 21)
 * @param scl  GPIO number for SCL (default: 22)
 */
esp_err_t ssd1306_init(uint8_t sda, uint8_t scl);

/** Clear the off-screen frame buffer. */
void ssd1306_clear(void);

/** Push the frame buffer to the display. */
void ssd1306_display(void);

/* ── Drawing primitives ──────────────────────────────────── */

/**
 * @brief Draw (or clear) a single pixel.
 * @param color true = white, false = black
 */
void ssd1306_draw_pixel(int x, int y, bool color);

/**
 * @brief Draw an ASCII string with an 6×8 font.
 * @param size  Scale factor (1 = normal, 2 = 2× size)
 * @param color true = white-on-black, false = black-on-white (inverted)
 */
void ssd1306_draw_string(int x, int y, const char *str, uint8_t size, bool color);

/**
 * @brief Fill a solid rectangle.
 * @param color true = white (fill), false = black (erase)
 */
void ssd1306_fill_rect(int x, int y, int w, int h, bool color);

/**
 * @brief Draw an empty rectangle border.
 */
void ssd1306_draw_rect(int x, int y, int w, int h, bool color);

/**
 * @brief Draw a monochrome bitmap.
 * @param x, y   Top-left corner
 * @param bitmap Pointer to the image data
 * @param w, h   Dimensions in pixels
 * @param color  true = white pixels from bitmap are white, false = white pixels are black
 */
void ssd1306_draw_bitmap(int x, int y, const uint8_t *bitmap, int w, int h, bool color);

/**
 * @brief Draw a circle using Midpoint Circle Algorithm.
 */
void ssd1306_draw_circle(int x0, int y0, int radius, bool color);

/**
 * @brief Fill the entire screen with a color.
 */
void ssd1306_fill_screen(bool color);

/**
 * @brief Draw a 1-pixel horizontal line.
 */
void ssd1306_draw_hline(int x, int y, int len);

/**
 * @brief Draw a 1-pixel vertical line.
 */
void ssd1306_draw_vline(int x, int y, int len);

/**
 * @brief Draw a line between two points using Bresenham's algorithm.
 */
void ssd1306_draw_line(int x0, int y0, int x1, int y1, bool color);

/**
 * @brief Invert the entire display (hardware-level).
 * @param invert true = white becomes black and vice versa
 */
void ssd1306_set_invert(bool invert);

#endif /* _SSD1306_H_ */
