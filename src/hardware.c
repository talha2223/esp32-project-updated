#include "hardware.h"
#include "driver/ledc.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/rmt.h"

#define LED_RMT_CHANNEL RMT_CHANNEL_1


static const char *TAG = "HARDWARE";

// Simple structure for RGB
typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} rgb_t;

static rgb_t leds[LED_STRIP_COUNT];

void hardware_init(void)
{
    // Initialize Buzzer
    ledc_timer_config_t ledc_timer = {
        .speed_mode       = LEDC_LOW_SPEED_MODE,
        .timer_num        = LEDC_TIMER_0,
        .duty_resolution  = LEDC_TIMER_10_BIT,
        .freq_hz          = 2000,
        .clk_cfg          = LEDC_AUTO_CLK
    };
    ledc_timer_config(&ledc_timer);

    ledc_channel_config_t ledc_channel = {
        .speed_mode     = LEDC_LOW_SPEED_MODE,
        .channel        = LEDC_CHANNEL_0,
        .timer_sel      = LEDC_TIMER_0,
        .intr_type      = LEDC_INTR_DISABLE,
        .gpio_num       = BUZZER_PIN,
        .duty           = 0,
        .hpoint         = 0
    };
    ledc_channel_config(&ledc_channel);

    /* Initialize WS2812 RMT Driver */
    rmt_config_t rmt_cfg = RMT_DEFAULT_CONFIG_TX(LED_STRIP_PIN, LED_RMT_CHANNEL);
    rmt_cfg.clk_div = 2; // 80MHz / 2 = 40MHz -> 1 tick = 25ns
    rmt_config(&rmt_cfg);
    rmt_driver_install(rmt_cfg.channel, 0, 0);

    ESP_LOGI(TAG, "Hardware (Buzzer & WS2812) initialized");
    
    // Test beep (blocking here is fine as it's init)
    buzzer_beep(2000, 100);
}


void buzzer_beep(uint32_t freq_hz, uint32_t duration_ms)
{
    if (freq_hz > 0) {
        ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, freq_hz);
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 512); // 50% duty
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
        
        if (duration_ms > 0) {
            vTaskDelay(pdMS_TO_TICKS(duration_ms));
            ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
            ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
        }
    } else {
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    }
}

void buzzer_on(uint32_t freq_hz)
{
    if (freq_hz > 0) {
        ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, freq_hz);
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 512);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    }
}

void buzzer_off(void)
{
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

void led_set_color(int index, uint8_t r, uint8_t g, uint8_t b)
{
    if (index >= 0 && index < LED_STRIP_COUNT) {
        leds[index].r = r;
        leds[index].g = g;
        leds[index].b = b;
    }
}

void led_fill(uint8_t r, uint8_t g, uint8_t b)
{
    for (int i = 0; i < LED_STRIP_COUNT; i++) {
        led_set_color(i, r, g, b);
    }
}

void led_show(void)
{
    // WS2812 Timings (1 tick = 25ns)
    // T0H = ~400ns, T0L = ~850ns
    // T1H = ~800ns, T1L = ~450ns
    const uint32_t t0h = 16; // 400 / 25
    const uint32_t t0l = 34; // 850 / 25
    const uint32_t t1h = 32; // 800 / 25
    const uint32_t t1l = 18; // 450 / 25

    size_t count = LED_STRIP_COUNT * 24;
    rmt_item32_t *items = (rmt_item32_t *)malloc(count * sizeof(rmt_item32_t));
    if (!items) return;

    int idx = 0;
    for (int i = 0; i < LED_STRIP_COUNT; i++) {
        // WS2812 expects colors in GRB order
        uint32_t color = (leds[i].g << 16) | (leds[i].r << 8) | leds[i].b;
        for (int b = 23; b >= 0; b--) {
            if (color & (1 << b)) {
                items[idx++].val = (t1l << 16) | (0 << 15) | (t1h) | (1 << 15);
            } else {
                items[idx++].val = (t0l << 16) | (0 << 15) | (t0h) | (1 << 15);
            }
        }
    }

    rmt_write_items(LED_RMT_CHANNEL, items, count, true);
    free(items);
}


void led_clear(void)
{
    led_fill(0, 0, 0);
    led_show();
}

void led_get_color(int index, uint8_t *r, uint8_t *g, uint8_t *b)
{
    if (index >= 0 && index < LED_STRIP_COUNT && r && g && b) {
        *r = leds[index].r;
        *g = leds[index].g;
        *b = leds[index].b;
    }
}
