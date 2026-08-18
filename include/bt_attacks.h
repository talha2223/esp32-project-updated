#ifndef _BT_ATTACKS_H_
#define _BT_ATTACKS_H_

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

typedef struct {
    uint8_t bda[6];
    char name[32];
    int rssi;
    bool is_ble;
} bt_device_t;

#define MAX_BT_DEVICES 20

typedef struct {
    bt_device_t devices[MAX_BT_DEVICES];
    int count;
} bt_scan_result_t;

typedef enum {
    BT_ATTACK_IDLE,
    BT_ATTACK_BLE_JAM,
    BT_ATTACK_MUSIC_DISRUPT,
} bt_attack_type_t;

esp_err_t bt_attacks_init(void);
esp_err_t bt_scan_start(void);
bt_scan_result_t* bt_get_scan_results(void);
esp_err_t bt_jammer_start(bt_attack_type_t type);
esp_err_t bt_jammer_stop(void);
bt_attack_type_t bt_get_current_attack(void);

#endif
