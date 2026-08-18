#ifndef _HARDWARE_H_
#define _HARDWARE_H_

#include <stdint.h>
#include "esp_err.h"

#define BUZZER_PIN       12
#define LED_STRIP_PIN    14
#define LED_STRIP_COUNT  8

#define OLED_SDA_PIN     21
#define OLED_SCL_PIN     22

void hardware_init(void);
void buzzer_beep(uint32_t freq_hz, uint32_t duration_ms);
void buzzer_on(uint32_t freq_hz);
void buzzer_off(void);
void led_set_color(int index, uint8_t r, uint8_t g, uint8_t b);
void led_fill(uint8_t r, uint8_t g, uint8_t b);
void led_show(void);
void led_clear(void);
void led_get_color(int index, uint8_t *r, uint8_t *g, uint8_t *b);

#endif /* _HARDWARE_H_ */
