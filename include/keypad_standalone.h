#ifndef _KEYPAD_STANDALONE_H_
#define _KEYPAD_STANDALONE_H_

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "driver/gpio.h"

/* -------------------------------------------------------
 * 3 x Push-Button interface
 * Wire each button between GND and the listed GPIO.
 * Internal pull-ups are enabled automatically.
 * -------------------------------------------------------
 *  BTN_UP     → GPIO 25   (navigate up)
 *  BTN_DOWN   → GPIO 26   (navigate down)
 *  BTN_SELECT → GPIO 27   (confirm / start attack)
 * ------------------------------------------------------- */

#define BTN_UP_PIN      GPIO_NUM_25
#define BTN_DOWN_PIN    GPIO_NUM_26
#define BTN_SELECT_PIN  GPIO_NUM_27

/* Key bitmasks for combo detection */
typedef enum {
    BTN_NONE   = 0,
    BTN_UP     = (1 << 0),
    BTN_DOWN   = (1 << 1),
    BTN_SELECT = (1 << 2),
    BTN_LEFT   = (1 << 3),
    BTN_RIGHT  = (1 << 4),
    BTN_BACK   = (1 << 5),
    BTN_STOP   = (1 << 6)
} btn_key_t;


esp_err_t  keypad_init(void);
btn_key_t  btn_scan(void);   /* returns bitmask of pressed buttons */
bool       btn_is_pressed(btn_key_t key); /* check raw state of a specific button */


/* Legacy helper used in standalone_ui.c — maps to btn_scan() */
static inline char keypad_scan(void) { return (char)btn_scan(); }

#endif /* _KEYPAD_STANDALONE_H_ */
