#include "led_patterns.h"
#include "hardware.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_random.h"
#include <math.h>

static const char *TAG = "LED_PATTERNS";

static led_pattern_t current_pattern = LED_NONE;
static int pattern_position = 0;
static bool pattern_running = false;
static uint32_t last_update_time = 0;
static uint32_t pattern_speed = 50; // Default speed

void led_pattern_matrix_rain(void);
void led_pattern_vu_meter(void);

void led_patterns_init(void)
{
    current_pattern = LED_NONE;
    pattern_position = 0;
    pattern_running = false;
    last_update_time = 0;
    ESP_LOGI(TAG, "LED patterns initialized");
}

void led_patterns_set_pattern(led_pattern_t pattern, uint32_t speed)
{
    current_pattern = pattern;
    pattern_position = 0;
    pattern_running = true;
    pattern_speed = speed;
    last_update_time = xTaskGetTickCount() * portTICK_PERIOD_MS;
    
    ESP_LOGI(TAG, "LED pattern set: %d", pattern);
}

void led_patterns_stop(void)
{
    pattern_running = false;
    current_pattern = LED_NONE;
    led_clear();
    ESP_LOGI(TAG, "LED patterns stopped");
}

void led_patterns_update(void)
{
    if (!pattern_running || current_pattern == LED_NONE) {
        return;
    }
    
    uint32_t current_time = xTaskGetTickCount() * portTICK_PERIOD_MS;
    
    if (current_time - last_update_time < pattern_speed) {
        return;
    }
    
    last_update_time = current_time;
    
    switch (current_pattern) {
        case LED_RAINBOW_WAVE:
            led_pattern_rainbow_wave();
            break;
        case LED_COLOR_FADE:
            led_pattern_color_fade();
            break;
        case LED_POLICE_FLASH:
            led_pattern_police_flash();
            break;
        case LED_RANDOM_COLORS:
            led_pattern_random_colors();
            break;
        case LED_KNIGHT_RIDER:
            led_pattern_knight_rider();
            break;
        case LED_FIRE_FLICKER:
            led_pattern_fire_flicker();
            break;
        case LED_OCEAN_WAVE:
            led_pattern_ocean_wave();
            break;
        case LED_STROBE:
            led_pattern_strobe();
            break;
        case LED_HEARTBEAT:
            led_pattern_heartbeat();
            break;
        case LED_MATRIX_RAIN:
            led_pattern_matrix_rain();
            break;
        case LED_VU_METER:
            led_pattern_vu_meter();
            break;
        default:
            break;
    }
    
    pattern_position++;
}

void led_pattern_rainbow_wave(void)
{
    for (int i = 0; i < LED_STRIP_COUNT; i++) {
        int hue = (pattern_position + i * 360 / LED_STRIP_COUNT) % 360;
        uint8_t r, g, b;
        hsv_to_rgb(hue, 255, 255, &r, &g, &b);
        led_set_color(i, r, g, b);
    }
    led_show();
}

void led_pattern_color_fade(void)
{
    static int fade_dir = 1;
    static int brightness = 0;
    
    brightness += fade_dir * 5;
    if (brightness >= 255 || brightness <= 0) {
        fade_dir *= -1;
        if (brightness < 0) brightness = 0;
        if (brightness > 255) brightness = 255;
    }
    
    led_fill(brightness, 0, 255 - brightness);
    led_show();
}

void led_pattern_police_flash(void)
{
    if ((pattern_position / 10) % 2 == 0) {
        led_fill(255, 0, 0); // Red
    } else {
        led_fill(0, 0, 255); // Blue
    }
    led_show();
}

void led_pattern_random_colors(void)
{
    for (int i = 0; i < LED_STRIP_COUNT; i++) {
        if (pattern_position % 5 == 0) {
            uint8_t r = esp_random() % 256;
            uint8_t g = esp_random() % 256;
            uint8_t b = esp_random() % 256;
            led_set_color(i, r, g, b);
        }
    }
    led_show();
}

void led_pattern_knight_rider(void)
{
    static int pos = 0;
    static int dir = 1;
    
    led_clear();
    
    // Main light
    led_set_color(pos, 255, 0, 0);
    
    // Trailing lights
    for (int i = 1; i <= 3; i++) {
        int trail_pos = pos - i * dir;
        if (trail_pos >= 0 && trail_pos < LED_STRIP_COUNT) {
            uint8_t brightness = 255 / (i + 1);
            led_set_color(trail_pos, brightness, 0, 0);
        }
    }
    
    led_show();
    
    pos += dir;
    if (pos >= LED_STRIP_COUNT - 1 || pos <= 0) {
        dir *= -1;
    }
}

void led_pattern_fire_flicker(void)
{
    for (int i = 0; i < LED_STRIP_COUNT; i++) {
        uint8_t r = 200 + (esp_random() % 56);
        uint8_t g = esp_random() % 100;
        uint8_t b = 0;
        led_set_color(i, r, g, b);
    }
    led_show();
}

void led_pattern_ocean_wave(void)
{
    for (int i = 0; i < LED_STRIP_COUNT; i++) {
        int wave = (pattern_position + i * 20) % 360;
        uint8_t r = 0;
        uint8_t g = 100 + (int)(100 * sin(wave * 3.14159 / 180));
        uint8_t b = 150 + (int)(105 * sin(wave * 3.14159 / 180));
        led_set_color(i, r, g, b);
    }
    led_show();
}

void led_pattern_strobe(void)
{
    static bool on = false;
    on = !on;
    
    if (on) {
        led_fill(255, 255, 255);
    } else {
        led_clear();
    }
    led_show();
}

void led_pattern_heartbeat(void)
{
    static int beat_phase = 0;
    static const uint8_t heartbeat_pattern[] = {50, 150, 255, 150, 50, 0, 0, 0, 50, 150, 255, 150, 50, 0, 0, 0};
    
    uint8_t brightness = heartbeat_pattern[beat_phase % 16];
    led_fill(brightness, 0, 0);
    led_show();
    
    if (pattern_position % 3 == 0) {
        beat_phase++;
    }
}

void led_pattern_matrix_rain(void)
{
    // Clear with slight fade effect
    for (int i = 0; i < LED_STRIP_COUNT; i++) {
        uint8_t r, g, b;
        led_get_color(i, &r, &g, &b);
        led_set_color(i, r > 20 ? r - 20 : 0, g > 20 ? g - 20 : 0, b > 20 ? b - 20 : 0);
    }
    
    // Add new rain drops
    if (pattern_position % 2 == 0) {
        int drop_pos = esp_random() % LED_STRIP_COUNT;
        led_set_color(drop_pos, 0, 255, 0);
    }
    
    led_show();
}

static int vu_level = 0;
void led_patterns_set_vu_level(int level)
{
    if (level < 0) level = 0;
    if (level > LED_STRIP_COUNT) level = LED_STRIP_COUNT;
    vu_level = level;
}

void led_pattern_vu_meter(void)
{
    led_clear();
    for (int i = 0; i < LED_STRIP_COUNT; i++) {
        if (i < vu_level) {
            if (i < 4) led_set_color(i, 0, 255, 0); // Green
            else if (i < 6) led_set_color(i, 255, 255, 0); // Yellow
            else led_set_color(i, 255, 0, 0); // Red
        }
    }
    led_show();
}

void hsv_to_rgb(int h, uint8_t s, uint8_t v, uint8_t *r, uint8_t *g, uint8_t *b)
{
    h = h % 360;
    float c = v * s / 255.0f;
    float x = c * (1 - fabsf((h / 60.0f) - 2 + (int)(h / 60) % 2));
    float m = v - c;
    
    float rf = 0, gf = 0, bf = 0;
    
    if (h < 60) {
        rf = c; gf = x; bf = 0;
    } else if (h < 120) {
        rf = x; gf = c; bf = 0;
    } else if (h < 180) {
        rf = 0; gf = c; bf = x;
    } else if (h < 240) {
        rf = 0; gf = x; bf = c;
    } else if (h < 300) {
        rf = x; gf = 0; bf = c;
    } else {
        rf = c; gf = 0; bf = x;
    }
    
    *r = (uint8_t)(rf + m);
    *g = (uint8_t)(gf + m);
    *b = (uint8_t)(bf + m);
}

led_pattern_t led_patterns_get_current_pattern(void)
{
    return current_pattern;
}

bool led_patterns_is_running(void)
{
    return pattern_running;
}

void led_patterns_set_speed(uint32_t speed)
{
    pattern_speed = speed;
}
