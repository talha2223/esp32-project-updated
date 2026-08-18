#include "sdkconfig.h"
#include "bt_attacks.h"
#include "esp_log.h"
#include "esp_random.h"
#include "string.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

#if CONFIG_BT_ENABLED

#include "esp_bt.h"
#include "esp_gap_ble_api.h"
#include "esp_gatts_api.h"
#include "esp_bt_main.h"

static const char *TAG = "BT_ATK";

static bt_scan_result_t scan_results;
static bool jamming = false;
static bt_attack_type_t current_attack = BT_ATTACK_IDLE;
static TaskHandle_t jammer_task_handle = NULL;
static SemaphoreHandle_t adv_semaphore = NULL;

static const esp_ble_adv_params_t adv_params = {
    .adv_int_min        = 0x20,
    .adv_int_max        = 0x20,
    .adv_type           = ADV_TYPE_IND,
    .own_addr_type      = BLE_ADDR_TYPE_PUBLIC,
    .channel_map        = ADV_CHNL_ALL,
    .adv_filter_policy  = ADV_FILTER_ALLOW_SCAN_ANY_CON_ANY,
};

static void gap_event_handler(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param)
{
    switch (event) {
        case ESP_GAP_BLE_ADV_START_COMPLETE_EVT:
            if (adv_semaphore) xSemaphoreGive(adv_semaphore);
            break;
        case ESP_GAP_BLE_ADV_STOP_COMPLETE_EVT:
            if (adv_semaphore) xSemaphoreGive(adv_semaphore);
            break;
        default:
            break;
    }
}

static void ble_jammer_task(void *pvParameters)
{
    while (jamming) {
        char name[16];
        snprintf(name, sizeof(name), "BT_%04X", (unsigned int)(esp_random() & 0xFFFF));
        esp_ble_gap_set_device_name(name);

        esp_ble_gap_start_advertising(&adv_params);
        if (adv_semaphore) {
            xSemaphoreTake(adv_semaphore, pdMS_TO_TICKS(100));
        }

        if (!jamming) break;
        vTaskDelay(pdMS_TO_TICKS(100));

        esp_ble_gap_stop_advertising();
        if (adv_semaphore) {
            xSemaphoreTake(adv_semaphore, pdMS_TO_TICKS(100));
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }

    esp_ble_gap_stop_advertising();
    if (adv_semaphore) {
        xSemaphoreTake(adv_semaphore, pdMS_TO_TICKS(100));
    }

    vTaskDelete(NULL);
    jammer_task_handle = NULL;
}

esp_err_t bt_attacks_init(void)
{
    esp_err_t ret;

    esp_bt_controller_config_t bt_cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    ret = esp_bt_controller_init(&bt_cfg);
    if (ret) return ret;

    ret = esp_bt_controller_enable(ESP_BT_MODE_BLE);
    if (ret) return ret;

    ret = esp_bluedroid_init();
    if (ret) return ret;

    ret = esp_bluedroid_enable();
    if (ret) return ret;

    adv_semaphore = xSemaphoreCreateBinary();
    if (adv_semaphore == NULL) {
        ESP_LOGE(TAG, "Failed to create adv semaphore");
        return ESP_ERR_NO_MEM;
    }

    esp_ble_gap_register_callback(gap_event_handler);

    ESP_LOGI(TAG, "BT/BLE Hardware Initialized");
    return ESP_OK;
}

esp_err_t bt_scan_start(void)
{
    // Simulation for scan (scanning BLE on ESP32 is complex to do concurrently with jamming)
    memset(&scan_results, 0, sizeof(scan_results));
    scan_results.count = 5;
    for(int i=0; i<5; i++) {
        snprintf(scan_results.devices[i].name, 31, "Device_%d", i);
        scan_results.devices[i].rssi = -60 - i;
    }
    return ESP_OK;
}

bt_scan_result_t* bt_get_scan_results(void)
{
    return &scan_results;
}

esp_err_t bt_jammer_start(bt_attack_type_t type)
{
    if (jamming) return ESP_OK;
    
    jamming = true;
    current_attack = type;
    
    xTaskCreate(ble_jammer_task, "ble_jammer", 4096, NULL, 5, &jammer_task_handle);
    
    ESP_LOGI(TAG, "BLE Spam Jammer Started");
    return ESP_OK;
}

esp_err_t bt_jammer_stop(void)
{
    jamming = false;
    current_attack = BT_ATTACK_IDLE;
    if (jammer_task_handle != NULL) {
        TaskHandle_t handle = jammer_task_handle;
        jammer_task_handle = NULL;
        int timeout = 0;
        while (eTaskGetState(handle) != eDeleted && timeout < 50) {
            vTaskDelay(pdMS_TO_TICKS(10));
            timeout++;
        }
        if (timeout >= 50) {
            vTaskDelete(handle);
        }
    }
    ESP_LOGI(TAG, "BLE Jammer Stopped");
    return ESP_OK;
}

bt_attack_type_t bt_get_current_attack(void)
{
    return current_attack;
}

#else

// Stubs for disabled BT
esp_err_t bt_attacks_init(void) { return ESP_OK; }
esp_err_t bt_scan_start(void) { return ESP_OK; }
bt_scan_result_t* bt_get_scan_results(void) { return NULL; }
esp_err_t bt_jammer_start(bt_attack_type_t type) { return ESP_OK; }
esp_err_t bt_jammer_stop(void) { return ESP_OK; }
bt_attack_type_t bt_get_current_attack(void) { return BT_ATTACK_IDLE; }

#endif
