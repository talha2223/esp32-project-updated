/**
 * @file keypad_standalone.c
 * @brief Push-button driver for standalone ESP32 UI
 *
 * Wiring (active-LOW, internal pull-up):
 *   Button → GPIO pin → GND
 *
 *   BTN_UP     → GPIO 25
 *   BTN_DOWN   → GPIO 26
 *   BTN_SELECT → GPIO 27
 */

#include "keypad_standalone.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "BTN";

/* Debounce time in ms */
#define DEBOUNCE_MS 50
#define LONG_PRESS_MS 800


/* Map each button to its GPIO */
static const struct {
    gpio_num_t pin;
    btn_key_t  key;
} BTN_MAP[] = {
    { BTN_UP_PIN,     BTN_UP     },
    { BTN_DOWN_PIN,   BTN_DOWN   },
    { BTN_SELECT_PIN, BTN_SELECT },
};
#define NUM_BTNS  (sizeof(BTN_MAP) / sizeof(BTN_MAP[0]))

/* Button state machine */
typedef enum {
    BTN_STATE_RELEASED,
    BTN_STATE_DEBOUNCE_PRESS,
    BTN_STATE_PRESSED,
    BTN_STATE_DEBOUNCE_RELEASE,
} btn_debounce_state_t;

static btn_debounce_state_t btn_state[NUM_BTNS];
static uint32_t debounce_start_ms[NUM_BTNS];
static uint32_t press_confirm_ms[NUM_BTNS];
static bool is_long_pressed[NUM_BTNS];

/**
 * @brief Initialise all button GPIO pins.
 *        Sets each pin as input with internal pull-up.
 */
esp_err_t keypad_init(void)
{
    gpio_config_t cfg = {
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };

    for (size_t i = 0; i < NUM_BTNS; i++) {
        cfg.pin_bit_mask = (1ULL << BTN_MAP[i].pin);
        esp_err_t err = gpio_config(&cfg);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Failed to configure GPIO %d", BTN_MAP[i].pin);
            return err;
        }
        btn_state[i] = BTN_STATE_RELEASED;
        debounce_start_ms[i] = 0;
        press_confirm_ms[i] = 0;
        is_long_pressed[i] = false;
    }

    ESP_LOGI(TAG, "Push-button driver initialised (%d buttons)", (int)NUM_BTNS);
    return ESP_OK;
}

/**
 * @brief Non-blocking button scan with state-machine debounce and long press.
 *        Returns BTN_BACK when SELECT is held for LONG_PRESS_MS.
 */
btn_key_t btn_scan(void)
{
    btn_key_t action = BTN_NONE;
    uint32_t now = xTaskGetTickCount() * portTICK_PERIOD_MS;
    
    for (size_t i = 0; i < NUM_BTNS; i++) {
        uint8_t raw = gpio_get_level(BTN_MAP[i].pin); // 0 = pressed, 1 = released
        
        switch (btn_state[i]) {
        case BTN_STATE_RELEASED:
            if (raw == 0) {
                debounce_start_ms[i] = now;
                btn_state[i] = BTN_STATE_DEBOUNCE_PRESS;
            }
            break;
            
        case BTN_STATE_DEBOUNCE_PRESS:
            if (raw == 1) {
                btn_state[i] = BTN_STATE_RELEASED; // bounce back
            } else if ((now - debounce_start_ms[i]) >= DEBOUNCE_MS) {
                press_confirm_ms[i] = now;
                is_long_pressed[i] = false;
                btn_state[i] = BTN_STATE_PRESSED;
                if (BTN_MAP[i].key != BTN_SELECT) {
                    action = BTN_MAP[i].key;
                    goto done;
                }
            }
            break;
            
        case BTN_STATE_PRESSED:
            if (raw == 1) {
                debounce_start_ms[i] = now;
                btn_state[i] = BTN_STATE_DEBOUNCE_RELEASE;
            } else if (BTN_MAP[i].key == BTN_SELECT && !is_long_pressed[i]) {
                if ((now - press_confirm_ms[i]) >= LONG_PRESS_MS) {
                    is_long_pressed[i] = true;
                    action = BTN_BACK;
                    goto done;
                }
            }
            break;
            
        case BTN_STATE_DEBOUNCE_RELEASE:
            if (raw == 0) {
                btn_state[i] = BTN_STATE_PRESSED; // bounce back
            } else if ((now - debounce_start_ms[i]) >= DEBOUNCE_MS) {
                btn_state[i] = BTN_STATE_RELEASED;
                if (BTN_MAP[i].key == BTN_SELECT && !is_long_pressed[i]) {
                    action = BTN_SELECT;
                    goto done;
                }
            }
            break;
        }
    }
    
done:
    return action;
}

bool btn_is_pressed(btn_key_t key)
{
    for (size_t i = 0; i < NUM_BTNS; i++) {
        if (BTN_MAP[i].key == key) {
            return gpio_get_level(BTN_MAP[i].pin) == 0;
        }
    }
    return false;
}


