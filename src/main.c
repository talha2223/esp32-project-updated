#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_task_wdt.h>
#include <esp_log.h>
#include <nvs_flash.h>
#include "server.h"
#include "wifiMng.h"
#include "dns.h"
#include "passwordMng.h"
#include "mitm.h"
#include "bt_attacks.h"
#ifdef STANDALONE_UI
#include "standalone_ui.h"
#endif

static const char *TAG = "APP_MAIN";

/**
 * @brief Block system when an unrecoverable error accurs.
 * 
 */
static void fatal_error_handler(const char* msg)
{ 
    while(true)
    {
        ESP_LOGE("FATAL_ERROR", "System blocked: %s", msg);
        vTaskDelay(pdMS_TO_TICKS(5000));
    } 
}


void app_main() 
{
    ESP_LOGI(TAG, "Starting application boot sequence...");

    /* Deinit WDT (Error can be ignored) */
    esp_task_wdt_deinit();

    /* Initialize NVS */
    ESP_LOGI(TAG, "Initializing NVS...");
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS needs erase, performing flash erase...");
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    /* Init password manager */
    ESP_LOGI(TAG, "Initializing Password Manager...");
    if(password_manager_init() != ESP_OK)
    {
        fatal_error_handler("Password Manager init failed");
    }

    /* Init MITM */
    ESP_LOGI(TAG, "Initializing MITM...");
    mitm_init();

    /* Init wifi */
    ESP_LOGI(TAG, "Initializing WiFi...");
    if(wifi_init() != ESP_OK)
    {
        fatal_error_handler("WiFi init failed");
    }

    /* Init Bluetooth (only if not standalone, or as requested) */
#ifndef STANDALONE_UI
    ESP_LOGI(TAG, "Initializing Bluetooth (Non-Standalone)...");
    bt_attacks_init();
#else
    ESP_LOGI(TAG, "Bluetooth init skipped for Standalone main task (will be handled by UI task)");
#endif

    #ifdef DEBUG
    esp_log_level_set("wifi", ESP_LOG_DEBUG);
    esp_log_level_set("esp_netif_lwip", ESP_LOG_DEBUG);
    #else
    esp_log_level_set("wifi", ESP_LOG_ERROR);
    esp_log_level_set("esp_netif_lwip", ESP_LOG_WARN);
    #endif

#ifndef STANDALONE_UI
    ESP_LOGI(TAG, "Starting Web Server and SoftAP...");
    wifi_start_softap();
    http_server_start();
#else
    ESP_LOGI(TAG, "Starting Standalone UI...");
    standalone_ui_start();
#endif

    /* Config wdt */
    ESP_LOGI(TAG, "Configuring Watchdog...");
    ESP_ERROR_CHECK(esp_task_wdt_init(10000, false));

    ESP_LOGI(TAG, "Main boot sequence complete. Main task suspending.");

    /* Suspend main task */
    vTaskSuspend(NULL); 
}