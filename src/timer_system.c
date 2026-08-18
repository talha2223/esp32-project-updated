#include "timer_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"
#include <stdio.h>

static const char *TAG = "TIMER_SYSTEM";

static esp_timer_handle_t timer_handle;
static bool timer_running = false;
static uint64_t start_time = 0;
static uint64_t elapsed_time = 0;
static timer_mode_t current_mode = TIMER_STOPWATCH;
static uint64_t alarm_time = 0;
static timer_callback_t alarm_callback = NULL;

static void timer_callback(void* arg)
{
    if (current_mode == TIMER_ALARM && alarm_callback) {
        alarm_callback();
    }
}

void timer_system_init(void)
{
    esp_timer_create_args_t timer_args = {
        .callback = &timer_callback,
        .name = "esp32_timer"
    };
    
    esp_err_t ret = esp_timer_create(&timer_args, &timer_handle);
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "Timer system initialized");
    } else {
        ESP_LOGE(TAG, "Failed to create timer: %s", esp_err_to_name(ret));
    }
}

void timer_start(timer_mode_t mode)
{
    current_mode = mode;
    start_time = esp_timer_get_time();
    timer_running = true;
    
    if (mode == TIMER_ALARM && alarm_time > 0) {
        uint64_t period = alarm_time - start_time;
        esp_timer_start_once(timer_handle, period);
    }
    
    ESP_LOGI(TAG, "Timer started in mode: %d", mode);
}

void timer_stop(void)
{
    if (timer_running) {
        esp_timer_stop(timer_handle);
        elapsed_time = esp_timer_get_time() - start_time;
        timer_running = false;
        ESP_LOGI(TAG, "Timer stopped");
    }
}

void timer_reset(void)
{
    timer_stop();
    elapsed_time = 0;
    start_time = 0;
    alarm_time = 0;
    ESP_LOGI(TAG, "Timer reset");
}

void timer_set_alarm(uint64_t alarm_ms, timer_callback_t callback)
{
    alarm_time = esp_timer_get_time() + (alarm_ms * 1000);
    alarm_callback = callback;
    ESP_LOGI(TAG, "Alarm set for %llu ms", alarm_ms);
}

uint64_t timer_get_elapsed_ms(void)
{
    if (timer_running) {
        return (esp_timer_get_time() - start_time) / 1000;
    }
    return elapsed_time / 1000;
}

uint64_t timer_get_elapsed_seconds(void)
{
    return timer_get_elapsed_ms() / 1000;
}

char* timer_format_time(uint64_t time_ms)
{
    static char time_str[32];
    uint64_t total_seconds = time_ms / 1000;
    uint64_t hours = total_seconds / 3600;
    uint64_t minutes = (total_seconds % 3600) / 60;
    uint64_t seconds = total_seconds % 60;
    
    if (hours > 0) {
        snprintf(time_str, sizeof(time_str), "%02llu:%02llu:%02llu", hours, minutes, seconds);
    } else {
        snprintf(time_str, sizeof(time_str), "%02llu:%02llu", minutes, seconds);
    }
    
    return time_str;
}

bool timer_is_running(void)
{
    return timer_running;
}

timer_mode_t timer_get_mode(void)
{
    return current_mode;
}

uint64_t timer_get_remaining_ms(void)
{
    if (current_mode == TIMER_ALARM && alarm_time > 0) {
        uint64_t current = esp_timer_get_time();
        if (current < alarm_time) {
            return (alarm_time - current) / 1000;
        }
    }
    return 0;
}

char* timer_get_formatted_elapsed(void)
{
    return timer_format_time(timer_get_elapsed_ms());
}

char* timer_get_formatted_remaining(void)
{
    return timer_format_time(timer_get_remaining_ms());
}
