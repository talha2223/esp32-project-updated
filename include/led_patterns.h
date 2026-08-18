#ifndef LED_PATTERNS_H
#define LED_PATTERNS_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    LED_NONE = -1,
    LED_RAINBOW_WAVE = 0,
    LED_COLOR_FADE = 1,
    LED_POLICE_FLASH = 2,
    LED_RANDOM_COLORS = 3,
    LED_KNIGHT_RIDER = 4,
    LED_FIRE_FLICKER = 5,
    LED_OCEAN_WAVE = 6,
    LED_STROBE = 7,
    LED_HEARTBEAT = 8,
    LED_MATRIX_RAIN = 9,
    LED_VU_METER = 10
} led_pattern_t;

// LED pattern functions
void led_patterns_init(void);
void led_patterns_set_pattern(led_pattern_t pattern, uint32_t speed);
void led_patterns_stop(void);
void led_patterns_update(void);

// Individual pattern functions
void led_pattern_rainbow_wave(void);
void led_pattern_color_fade(void);
void led_pattern_police_flash(void);
void led_pattern_random_colors(void);
void led_pattern_knight_rider(void);
void led_pattern_fire_flicker(void);
void led_pattern_ocean_wave(void);
void led_pattern_strobe(void);
void led_pattern_heartbeat(void);
void led_pattern_matrix_rain(void);

// Utility functions
void hsv_to_rgb(int h, uint8_t s, uint8_t v, uint8_t *r, uint8_t *g, uint8_t *b);

// Getters
led_pattern_t led_patterns_get_current_pattern(void);
bool led_patterns_is_running(void);
void led_patterns_set_speed(uint32_t speed);
void led_patterns_set_vu_level(int level);

#endif // LED_PATTERNS_H
