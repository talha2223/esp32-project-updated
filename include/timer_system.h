#ifndef TIMER_SYSTEM_H
#define TIMER_SYSTEM_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    TIMER_STOPWATCH = 0,
    TIMER_ALARM = 1,
    TIMER_COUNTDOWN = 2
} timer_mode_t;

typedef void (*timer_callback_t)(void);

// Timer system functions
void timer_system_init(void);
void timer_start(timer_mode_t mode);
void timer_stop(void);
void timer_reset(void);
void timer_set_alarm(uint64_t alarm_ms, timer_callback_t callback);

// Time getters
uint64_t timer_get_elapsed_ms(void);
uint64_t timer_get_elapsed_seconds(void);
uint64_t timer_get_remaining_ms(void);

// Formatted time strings
char* timer_format_time(uint64_t time_ms);
char* timer_get_formatted_elapsed(void);
char* timer_get_formatted_remaining(void);

// Status functions
bool timer_is_running(void);
timer_mode_t timer_get_mode(void);

#endif // TIMER_SYSTEM_H
