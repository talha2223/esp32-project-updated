#include "hacker_pet.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include "ssd1306.h"
#include "esp_timer.h"
#include <string.h>

static const char *TAG = "PET";
static pet_state_t pet_state;
static const char *NVS_NAMESPACE = "storage";
static const char *NVS_KEY = "pet_state";

void pet_init(void)
{
    memset(&pet_state, 0, sizeof(pet_state));
    pet_load();
    if (pet_state.level == 0) {
        pet_state.level = 1;
        pet_state.mood = PET_MOOD_HAPPY;
        pet_save();
    }
    ESP_LOGI(TAG, "Pet initialized: Lvl %d, EXP %d", (int)pet_state.level, (int)pet_state.exp);
}

void pet_load(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);
    if (err == ESP_OK) {
        size_t size = sizeof(pet_state);
        nvs_get_blob(handle, NVS_KEY, &pet_state, &size);
        nvs_close(handle);
    }
}

void pet_save(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err == ESP_OK) {
        nvs_set_blob(handle, NVS_KEY, &pet_state, sizeof(pet_state));
        nvs_commit(handle);
        nvs_close(handle);
    }
}

void pet_add_exp(uint32_t amount)
{
    pet_state.exp += amount;
    uint32_t needed = pet_state.level * 200;
    if (pet_state.exp >= needed) {
        pet_state.exp -= needed;
        pet_state.level++;
        pet_state.mood = PET_MOOD_HAPPY;
        ESP_LOGI(TAG, "Pet Leveled Up! Now Level %d", (int)pet_state.level);
    }
    pet_save();
}

pet_state_t* pet_get_state(void)
{
    return &pet_state;
}

void pet_render(int x, int y)
{
    static int frame = 0;
    frame++;

    int bounce = (frame / 10) % 2;
    
    // Draw body
    ssd1306_draw_rect(x, y + bounce, 10, 10, 1);
    
    // Eyes based on mood
    if (pet_state.mood == PET_MOOD_HAPPY) {
        ssd1306_draw_pixel(x + 2, y + 3 + bounce, 1);
        ssd1306_draw_pixel(x + 7, y + 3 + bounce, 1);
        ssd1306_draw_line(x + 3, y + 7 + bounce, x + 6, y + 7 + bounce, 1); // smile
    } else if (pet_state.mood == PET_MOOD_ANGRY) {
        ssd1306_draw_line(x + 1, y + 2 + bounce, x + 3, y + 4 + bounce, 1);
        ssd1306_draw_line(x + 8, y + 2 + bounce, x + 6, y + 4 + bounce, 1);
        ssd1306_draw_line(x + 3, y + 8 + bounce, x + 6, y + 8 + bounce, 1); // frown
    } else {
        ssd1306_draw_pixel(x + 2, y + 4 + bounce, 1);
        ssd1306_draw_pixel(x + 7, y + 4 + bounce, 1);
    }

    // Antenna/Hacker look
    ssd1306_draw_vline(x + 5, y - 3 + bounce, 3);
    ssd1306_draw_pixel(x + 5, y - 4 + bounce, (frame / 5) % 2); // blinky light
}
