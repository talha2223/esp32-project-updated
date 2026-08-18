#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "esp_spiffs.h"
#include "esp_log.h"
#include "passwordMng.h"
#include "libpcap.h"
#include "sniffer.h"
#include "hacker_pet.h"


static const char *TAG = "PASSWORD_MANAGER";
static QueueHandle_t password_queue = NULL;
#define QUEUE_LENGTH 16
#define PASSWORD_ITEM_SIZE 128


static esp_err_t password_manager_check_space(size_t data_to_write)
{
    size_t total = 0, used = 0;
    if (esp_spiffs_info(NULL, &total, &used) != ESP_OK) 
    {
        return ESP_FAIL;
    }
    /* Check space */
    if ((total - used) < data_to_write)
    {
        ESP_LOGE(TAG, "Not enough space!");
        return ESP_FAIL;
    }

    return ESP_OK;
}


static void password_manager_save_spiffs(char *text)
{
    if(password_manager_check_space(strlen(text)) != ESP_OK )
    {
        return;
    }

    FILE *file = fopen(PASSWORD_FILE, "a");
    if (file == NULL) {
        ESP_LOGE(TAG, "Unable to open %s file!", PASSWORD_FILE);
        return;
    }

    fprintf(file, "%s\n", text);
    fclose(file);
    pet_add_exp(100);
}


static void password_manager_task(void *arg)
{
    char text_buffer[PASSWORD_ITEM_SIZE] = { 0 };

    while (1) {
        if (xQueueReceive(password_queue, text_buffer, pdMS_TO_TICKS(100))) {
            password_manager_save_spiffs(text_buffer);
        }
    }
}


esp_err_t password_manager_init(void)
{
    password_queue = xQueueCreate(QUEUE_LENGTH, PASSWORD_ITEM_SIZE);

    if (password_queue == NULL) {
        ESP_LOGE(TAG, "Unable to create queue!");
        return ESP_FAIL;
    }

    xTaskCreate(password_manager_task, "password_manager_task", 4096, NULL, 5, NULL);

    return ESP_OK;
}


esp_err_t password_manager_save(char *text)
{
    if (password_queue == NULL) {
        return ESP_FAIL;
    }

    if (xQueueSend(password_queue, text, pdMS_TO_TICKS(10)) != pdTRUE) {
        ESP_LOGW(TAG, "Password queue full, saving directly");
        password_manager_save_spiffs(text);
        return ESP_OK;
    }

    return ESP_OK;
}


esp_err_t password_manager_get_passwords(char *buffer, size_t size)
{
    FILE *file = fopen(PASSWORD_FILE, "r");
    if (file == NULL) {
        return ESP_FAIL;
    }

    size_t read_bytes = fread(buffer, 1, size - 1, file);
    buffer[read_bytes] = '\0';

    fclose(file);
    return ESP_OK;
}

esp_err_t password_manager_clear_passwords(void)
{
    FILE *file = fopen(PASSWORD_FILE, "w");
    if (file == NULL) {
        return ESP_FAIL;
    }

    fclose(file);
    return ESP_OK;
}
