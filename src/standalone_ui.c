#include <stdio.h>
#include <string.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "standalone_ui.h"
#include "ssd1306.h"
#include "keypad_standalone.h"
#include "sniffer.h"
#include "evil_twin.h"
#include "deauther.h"
#include "karma_attack.h"
#include "mitm.h"
#include "target.h"
#include "wifi_attacks.h"
#include "wifiMng.h"
#include "hardware.h"
#include "passwordMng.h"
#include "music_player.h"
#include "led_patterns.h"
#include "timer_system.h"
#include "game_engine.h"
#include "talha_img.h"
#include "bt_attacks.h"
#include "hacker_pet.h"
#include "ui_icons.h"
#include "config.h"
#include "nvs_keys.h"
#include "aircrack.h"

/* ─── Display constants for 128x64 ─────────────────────── */
#define DISP_W       128
#define DISP_H        64
#define TITLE_Y        0
#define CONTENT_Y     14
#define STATUS_Y      55
#define MAX_VISIBLE    3

/* ─── UI states ─────────────────────────────────────────── */
typedef enum {
    MODE_BOOT_SPLASH,
    MODE_MAIN_MENU,
    MODE_WIFI_MENU,
    MODE_SCANNING,
    MODE_TARGET_LIST,
    MODE_TARGET_DETAIL,
    MODE_ATTACK_TYPE_SELECT,
    MODE_ATTACK_RUNNING,
    MODE_BT_JAMMER,
    MODE_PASSWORDS,
    MODE_LED_CONTROL,
    MODE_MUSIC,
    MODE_GAMES,
    MODE_TIMER,
    MODE_INFO,
    MODE_DRAWING,
    MODE_FUN,
    MODE_RADAR,
    MODE_DASHBOARD,
    MODE_KARMA_SCAN,
    MODE_KARMA_SHOW_PROBES,
    MODE_KARMA_RUNNING,
    MODE_MITM_CLIENTS,
    MODE_AP_CONFIG,
    MODE_AP_EDIT_TEXT,
    MODE_AIRCRACK
} ui_mode_t;

/* ─── Main menu ──────────────────────────────────────────── */
static const char *MENU_ITEMS[] = {
    "WIFI ATTACKS",
    "BT JAMMER",
    "SIGNAL RADAR",
    "DASHBOARD",
    "PASSWORDS",
    "LED CONTROL",
    "MUSIC PLAYER",
    "GAME CENTER",
    "CLOCK/TIMER",
    "AP CONFIG",
    "SYSTEM INFO",
    "PIXEL DRAW",
    "FUN STUFF"
};
#define MENU_COUNT  13

static const uint8_t* MENU_ICONS[] = {
    icon_wifi, icon_bt, icon_radar, icon_dashboard, 
    icon_pass, icon_led, icon_music, icon_games,
    icon_timer, icon_info, icon_info, icon_draw, icon_fun
};

/* ─── WiFi submenu ──────────────────────────────────────── */
static const char *WIFI_MENU_ITEMS[] = {
    "Scan & Attack",
    "Evil Twin",
    "Flood Attack",
    "Karma Attack",
    "Back"
};
#define WIFI_MENU_COUNT 5

/* ─── AP Config submenu ─────────────────────────────────── */
static const char *AP_CFG_ITEMS[] = {
    "Edit SSID",
    "Edit Password",
    "Channel",
    "Apply & Restart AP",
    "Back"
};
#define AP_CFG_COUNT 5

/* ─── State variables ────────────────────────────────────── */
static ui_mode_t current_mode   = MODE_MAIN_MENU;
static int       menu_idx       = 0;

static int       target_idx     = 0;
static int       target_scroll  = 0;

static aps_info_t scan_results;

static char      status_msg[64] = "READY";
static bool      attack_running = false;

/* WiFi submenu selection */
static int wifi_menu_idx = 0;
static int wifi_scroll = 0;

/* Game selection */
static int game_sel_idx = 0;
static int game_scroll = 0;
static uint32_t game_exit_held_time = 0;
static const char *GAME_LIST[] = {
    "Mario Game",
    "Space Shooter",
    "Pong",
    "Snake",
    "Tekken ESP",
    "Hill Climb",
    "Back"
};
#define GAME_LIST_COUNT 7

/* Pixel Drawing */
#define DRAW_GRID_W 32
#define DRAW_GRID_H 11
static uint8_t draw_buffer[DRAW_GRID_H][DRAW_GRID_W];
static int draw_cursor_x = 0;
static int draw_cursor_y = 0;

/* Fun Stuff */
static int fun_sel_idx = 0;
static int fun_scroll = 0;
static int fun_sub_mode = 0;
static int dice_value = 1;
static int phrase_idx = 0;
static int fun_anim_tick = 0;
static const char *fun_items[] = {
    "Dice Roll",
    "Quotes",
    "Color Fill",
    "LED Flash",
    "Screen Pattern",
    "Back"
};
#define FUN_ITEM_COUNT 6
static const char *fun_phrases[] = {
    "Hello World!", "You are awesome!", "Keep smiling!", "Today is your day!",
    "Be the change!", "Stay curious!", "Dream big!", "You got this!",
    "Make it happen!", "Spread kindness!", "Think positive!", "Never give up!",
    "Believe in you!", "Create something!", "Enjoy the ride!"
};
#define FUN_PHRASE_COUNT 15

/* ─── Passwords View State ───────────────────────────────── */
static char        passwords_buf[2048];
static int         passwords_line_start[64];
static int         passwords_line_count = 0;
static int         passwords_scroll     = 0;
static int         passwords_sel_idx    = 0;
static bool        passwords_loaded     = false;

/* ─── Karma State ────────────────────────────────────────── */
static probe_request_list_t karma_probes;
static int karma_probe_idx = 0;


/* ─── MITM State ─────────────────────────────────────────── */
static client_list_t mitm_client_list;
static int mitm_client_scroll = 0;

/* ─── AP Config State ────────────────────────────────────── */
static int ap_config_sel = 0;
static int ap_scroll = 0;
static int ap_edit_chan  = 1;
static char ap_edit_ssid[33];
static char ap_edit_pass[65];
static int ap_edit_field = 0; // 0 = ssid, 1 = pass
static int ap_edit_pos   = 0;
static char ap_edit_buf[65];
static int  ap_edit_len  = 0;
static const char AP_CHARSET[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 _-.";
#define AP_CHARSET_LEN (sizeof(AP_CHARSET)-1)

/* ─── Aircrack State ─────────────────────────────────────── */
static char aircrack_result[64];
static int aircrack_timer = 0;

/* ─── Rendering Helpers ──────────────────────────────────── */
static void ui_draw_icon(int x, int y, const uint8_t *icon, bool color)
{
    ssd1306_draw_bitmap(x, y, icon, 12, 12, color);
}

static void ui_draw_scrollbar(int current, int total, int visible)
{
    if (total <= visible) return;
    int x = DISP_W - 3;
    int y_start = CONTENT_Y;
    int h_total = STATUS_Y - CONTENT_Y - 2;
    int bar_h = (h_total * visible) / total;
    int bar_y = y_start + (h_total * current) / total;
    ssd1306_draw_vline(x + 1, y_start, h_total);
    ssd1306_fill_rect(x, bar_y, 3, bar_h, true);
}

static void draw_centered_string(int y, const char *str, uint8_t size, bool color)
{
    if (!str) return;
    int tx = (DISP_W - (int)strlen(str) * 6 * size) / 2;
    if (tx < 0) tx = 0;
    ssd1306_draw_string(tx, y, str, size, color);
}

static void draw_title(const char *title)
{
    ssd1306_draw_hline(0, TITLE_Y + 10, DISP_W);
    ssd1306_draw_line(0, TITLE_Y + 11, 10, TITLE_Y + 11, 1);
    ssd1306_draw_line(DISP_W - 10, TITLE_Y + 11, DISP_W, TITLE_Y + 11, 1);
    draw_centered_string(TITLE_Y + 1, title, 1, true);
}

static void draw_status(const char *msg)
{
    ssd1306_draw_hline(0, STATUS_Y - 2, DISP_W);
    pet_state_t *ps = pet_get_state();
    int pet_x = 2, pet_y = STATUS_Y;
    ssd1306_draw_rect(pet_x, pet_y, 8, 8, 1);
    if (ps->mood == PET_MOOD_HAPPY) {
        ssd1306_draw_pixel(pet_x+2, pet_y+2, 1); ssd1306_draw_pixel(pet_x+5, pet_y+2, 1);
        ssd1306_draw_pixel(pet_x+3, pet_y+5, 1); ssd1306_draw_pixel(pet_x+4, pet_y+5, 1);
    } else {
        ssd1306_draw_pixel(pet_x+2, pet_y+3, 1); ssd1306_draw_pixel(pet_x+5, pet_y+3, 1);
        ssd1306_draw_hline(pet_x+3, pet_y+6, 2);
    }
    if (attack_running) {
        static int flash = 0;
        if ((flash++ / 5) % 2) ssd1306_draw_circle(15, STATUS_Y + 4, 2, 1);
    }
    ssd1306_draw_string(22, STATUS_Y, msg, 1, true);
    char ut[10];
    uint32_t s = esp_timer_get_time() / 1000000;
    snprintf(ut, sizeof(ut), "%02d:%02d", (int)(s/60)%60, (int)(s%60));
    ssd1306_draw_string(DISP_W - 32, STATUS_Y, ut, 1, true);
}

static void ensure_visible(int idx, int *offset, int count, int visible_count)
{
    if (idx < *offset) *offset = idx;
    if (idx >= *offset + visible_count) *offset = idx - visible_count + 1;
    if (*offset < 0) *offset = 0;
}

static const char* auth_mode_to_str(wifi_auth_mode_t mode)
{
    switch(mode) {
        case WIFI_AUTH_OPEN: return "OPEN";
        case WIFI_AUTH_WEP: return "WEP";
        case WIFI_AUTH_WPA_PSK: return "WPA";
        case WIFI_AUTH_WPA2_PSK: return "WPA2";
        case WIFI_AUTH_WPA_WPA2_PSK: return "WPA/WPA2";
        case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA2-ENT";
        case WIFI_AUTH_WPA3_PSK: return "WPA3";
        case WIFI_AUTH_WPA2_WPA3_PSK: return "WPA2/3";
        default: return "?";
    }
}

/* ─── Main menu render ────────────────────────────────────── */
static void render_main_menu(void)
{
    draw_title("SYSTEM MAIN");
    static int scroll = 0;
    ensure_visible(menu_idx, &scroll, MENU_COUNT, MAX_VISIBLE);
    for (int i = 0; i < MAX_VISIBLE; i++) {
        int idx = i + scroll;
        if (idx >= MENU_COUNT) break;
        int y = CONTENT_Y + 2 + i * 14;
        bool sel = (idx == menu_idx);
        if (sel) {
            ssd1306_fill_rect(0, y - 1, DISP_W - 5, 13, true);
            ui_draw_icon(4, y, MENU_ICONS[idx], false);
            ssd1306_draw_string(22, y + 2, MENU_ITEMS[idx], 1, false);
        } else {
            ui_draw_icon(4, y, MENU_ICONS[idx], true);
            ssd1306_draw_string(22, y + 2, MENU_ITEMS[idx], 1, true);
        }
    }
    ui_draw_scrollbar(menu_idx, MENU_COUNT, MAX_VISIBLE);
    draw_status("NAV: U/D SEL: EXEC");
}

/* ─── WiFi submenu render ─────────────────────────────────── */
static void render_wifi_menu(void)
{
    draw_title("WIFI MODULE");
    #define WIFI_VISIBLE 3
    ensure_visible(wifi_menu_idx, &wifi_scroll, WIFI_MENU_COUNT, WIFI_VISIBLE);
    int count = WIFI_MENU_COUNT - wifi_scroll;
    if (count > WIFI_VISIBLE) count = WIFI_VISIBLE;
    for (int i = 0; i < count; i++) {
        int idx = i + wifi_scroll;
        int y = CONTENT_Y + 2 + i * 11;
        bool sel = (idx == wifi_menu_idx);
        if (sel) {
            ssd1306_fill_rect(2, y - 1, DISP_W - 10, 10, true);
            ssd1306_draw_string(8, y, WIFI_MENU_ITEMS[idx], 1, false);
        } else {
            ssd1306_draw_string(8, y, WIFI_MENU_ITEMS[idx], 1, true);
        }
    }
    ui_draw_scrollbar(wifi_menu_idx, WIFI_MENU_COUNT, WIFI_VISIBLE);
    draw_status("U/D: Nav SEL: Select");
}

/* ─── BT Jammer ────────────────────────────────────────── */
static void render_bt_jammer(void)
{
    draw_title("RF JAMMER");
    if (attack_running) {
        draw_centered_string(25, "SPAMMING BLE...", 1, true);
        static int dots = 0;
        char dbuf[8];
        snprintf(dbuf, sizeof(dbuf), "%.*s", (dots / 3) % 4 + 1, "....");
        draw_centered_string(40, dbuf, 1, true);
        dots++;
    } else {
        draw_centered_string(25, "BLE Jammer Idle", 1, true);
        draw_centered_string(40, "SEL: Start Jamming", 1, true);
    }
    draw_status("SEL:Toggle BACK:Exit");
}

/* ─── WiFi Radar Renderer ───────────────────────────────── */
#define RSSI_HIST_LEN 10
static int rssi_history[RSSI_HIST_LEN];
static int rssi_hist_idx = 0;
static int rssi_hist_filled = 0;

static void render_radar(void)
{
    draw_title("SIGNAL RADAR");
    wifi_sniffer_get_aps(&scan_results);
    if (scan_results.count == 0) {
        draw_centered_string(30, "Searching...", 1, true);
        draw_status("LIVE UPDATING...");
        return;
    }
    int max_show = (scan_results.count > 5) ? 5 : scan_results.count;
    for (int i = 0; i < max_show; i++) {
        int rssi = scan_results.ap[i].rssi;
        int bar_w = (rssi + 100) * 1.2;
        if (bar_w < 2) bar_w = 2;
        if (bar_w > 90) bar_w = 90;
        int y = 15 + i * 8;
        ssd1306_fill_rect(2, y+1, bar_w, 4, 1);
        char ssid[12];
        snprintf(ssid, sizeof(ssid), "%.8s", (char*)scan_results.ap[i].ssid);
        ssd1306_draw_string(95, y, ssid, 1, true);
        if (i == 0) {
            if (rssi > -50) led_fill(0, 255, 0);
            else if (rssi > -70) led_fill(255, 255, 0);
            else led_fill(255, 0, 0);
            led_show();

            /* Track RSSI history for top AP and compute trend */
            rssi_history[rssi_hist_idx] = rssi;
            rssi_hist_idx = (rssi_hist_idx + 1) % RSSI_HIST_LEN;
            if (rssi_hist_filled < RSSI_HIST_LEN) rssi_hist_filled++;

            if (rssi_hist_filled >= 6) {
                int recent_sum = 0, old_sum = 0;
                int recent_cnt = 3, old_cnt = 3;
                for (int j = 0; j < recent_cnt; j++) {
                    int idx = (rssi_hist_idx - 1 - j + RSSI_HIST_LEN) % RSSI_HIST_LEN;
                    recent_sum += rssi_history[idx];
                }
                for (int j = 0; j < old_cnt; j++) {
                    int idx = (rssi_hist_idx - 1 - recent_cnt - j + RSSI_HIST_LEN) % RSSI_HIST_LEN;
                    old_sum += rssi_history[idx];
                }
                int recent_avg = recent_sum / recent_cnt;
                int old_avg = old_sum / old_cnt;
                int diff = recent_avg - old_avg;
                char dir[16];
                if (diff > 3) {
                    ssd1306_draw_line(10, 48, 10, 38, 1);
                    ssd1306_draw_line(5, 43, 10, 38, 1);
                    ssd1306_draw_line(15, 43, 10, 38, 1);
                    snprintf(dir, sizeof(dir), "CLOSER %d", rssi);
                    ssd1306_draw_string(22, 41, dir, 1, true);
                } else if (diff < -3) {
                    ssd1306_draw_line(10, 38, 10, 48, 1);
                    ssd1306_draw_line(5, 43, 10, 48, 1);
                    ssd1306_draw_line(15, 43, 10, 48, 1);
                    snprintf(dir, sizeof(dir), "FARTHER %d", rssi);
                    ssd1306_draw_string(22, 41, dir, 1, true);
                } else {
                    ssd1306_draw_hline(5, 41, 10);
                    ssd1306_draw_hline(5, 46, 10);
                    snprintf(dir, sizeof(dir), "STEADY %d", rssi);
                    ssd1306_draw_string(22, 43, dir, 1, true);
                }
            }
        }
    }
    draw_status("LIVE UPDATING...");
}

/* ─── Dashboard ─────────────────────────────────────────── */
static void render_dashboard(void)
{
    draw_title("DASHBOARD");
    char buf[32];
    uint32_t free_heap = esp_get_free_heap_size();
    uint32_t min_heap = esp_get_minimum_free_heap_size();
    snprintf(buf, sizeof(buf), "HEAP: %d KB", (int)free_heap/1024);
    ssd1306_draw_string(4, 16, buf, 1, true);
    ssd1306_draw_rect(4, 26, 100, 6, 1);
    int ram_p = ((320000 - free_heap) * 100) / 320000;
    ssd1306_fill_rect(4, 26, ram_p > 100 ? 100 : ram_p, 6, 1);
    snprintf(buf, sizeof(buf), "MIN:  %d KB", (int)min_heap/1024);
    ssd1306_draw_string(4, 36, buf, 1, true);
    ssd1306_draw_string(4, 46, "CPU: 240MHZ DUAL", 1, true);
    draw_status("SYSTEM STABLE");
}

/* ─── Scanning screen ────────────────────────────────────── */
static void render_scanning(void)
{
    draw_title("SCANNING");
    draw_centered_string(25, "Searching", 1, true);
    static int dots = 0;
    char dbuf[8];
    snprintf(dbuf, sizeof(dbuf), "%.*s", (dots/2) % 4 + 1, "....");
    draw_centered_string(40, dbuf, 1, true);
    dots++;
    draw_status("PLEASE WAIT");
}

/* ─── Target list render ─────────────────────────────────── */
static void render_target_list(void)
{
    draw_title("TARGET LIST");
    if (scan_results.count == 0) {
        draw_centered_string(30, "No networks", 1, true);
        draw_status("BACK:Exit");
        return;
    }
    ensure_visible(target_idx, &target_scroll, scan_results.count, 4);
    for (int i = 0; i < 4; i++) {
        int idx = i + target_scroll;
        if (idx >= scan_results.count) break;
        int y = CONTENT_Y + i * 10;
        bool sel = (idx == target_idx);
        if (sel) ssd1306_fill_rect(0, y - 1, DISP_W - 5, 9, true);
        char ssid[16];
        snprintf(ssid, sizeof(ssid), "%d %.10s", scan_results.ap[idx].primary, (char*)scan_results.ap[idx].ssid);
        ssd1306_draw_string(2, y, ssid, 1, !sel);
    }
    ui_draw_scrollbar(target_idx, scan_results.count, 4);
    draw_status("SEL:Detail BACK:Exit");
}

/* ─── Target Detail View ──────────────────────────────────── */
static void render_target_detail(void)
{
    draw_title("AP DETAILS");
    if (target_idx >= scan_results.count) { current_mode = MODE_TARGET_LIST; return; }
    wifi_ap_record_t *ap = &scan_results.ap[target_idx];
    char line[22];
    // SSID
    snprintf(line, sizeof(line), "%.16s", (char*)ap->ssid);
    ssd1306_draw_string(2, CONTENT_Y, line, 1, true);
    // BSSID
    snprintf(line, sizeof(line), "%02X:%02X:%02X:%02X:%02X:%02X",
             ap->bssid[0], ap->bssid[1], ap->bssid[2],
             ap->bssid[3], ap->bssid[4], ap->bssid[5]);
    ssd1306_draw_string(2, CONTENT_Y + 10, line, 1, true);
    // Channel, RSSI, Auth
    snprintf(line, sizeof(line), "CH:%d RSSI:%d %s",
             ap->primary, ap->rssi, auth_mode_to_str(ap->authmode));
    ssd1306_draw_string(2, CONTENT_Y + 20, line, 1, true);
    // Vendor
    vendors_t v = getVendor((char*)ap->ssid, ap->bssid);
    snprintf(line, sizeof(line), "Vendor: %s", vendorToString(v));
    ssd1306_draw_string(2, CONTENT_Y + 30, line, 1, true);
    // Handshake/PMKID status
    int hs = wifi_sniffer_get_handshake_status_for_target(ap->bssid);
    if (hs & 1) ssd1306_draw_string(2, CONTENT_Y + 40, "HS: CAPTURED", 1, true);
    else if (hs & 2) ssd1306_draw_string(2, CONTENT_Y + 40, "PMKID: OK", 1, true);
    draw_status("SEL:Attack BACK:Back");
}

/* ─── Attack type select ────────────────────────────────── */
static const char *ATTACK_TYPE_NAMES[] = {
    "Basic Deauth", "Disassoc Frame", "Broadcast Flood", "Auth Flood",
    "Assoc Flood", "CSA Spoofing", "EAPOL-Logoff", "EAPOL-Start",
    "EAP Failure", "EAP ID Spam", "Block Handshake", "WPA3 SAE Flood",
    "PMF Downgrade", "NAV Abuse", "Beacon Spam", "Beacon Flood"
};
#define NUM_ATTACK_TYPES 16
static int attack_type_idx = 0;

static void render_attack_type_select(void)
{
    draw_title("SELECT TYPE");
    static int scroll = 0;
    ensure_visible(attack_type_idx, &scroll, NUM_ATTACK_TYPES, 4);
    for (int i = 0; i < 4; i++) {
        int idx = i + scroll;
        if (idx >= NUM_ATTACK_TYPES) break;
        int y = CONTENT_Y + i * 10;
        bool sel = (idx == attack_type_idx);
        if (sel) ssd1306_fill_rect(2, y - 1, DISP_W - 8, 9, true);
        ssd1306_draw_string(4, y, ATTACK_TYPE_NAMES[idx], 1, !sel);
    }
    ui_draw_scrollbar(attack_type_idx, NUM_ATTACK_TYPES, 4);
    draw_status("SEL:Run Atk");
}

/* ─── Attack running screen ──────────────────────────────── */
static void render_attack_running(void)
{
    draw_title("EXECUTING");
    if (target_idx < scan_results.count) {
        char ssid[32];
        snprintf(ssid, sizeof(ssid), "TGT: %.12s", (char *)scan_results.ap[target_idx].ssid);
        draw_centered_string(CONTENT_Y + 5, ssid, 1, true);
    }
    static int tick = 0;
    draw_centered_string(CONTENT_Y + 20, status_msg, 1, true);

    // Handshake capture status
    if (target_idx < scan_results.count) {
        int hs = wifi_sniffer_get_handshake_status_for_target(scan_results.ap[target_idx].bssid);
        char hs_str[22];
        if (hs & 1) snprintf(hs_str, sizeof(hs_str), "HS:CAPTURED!");
        else if (hs & 2) snprintf(hs_str, sizeof(hs_str), "PMKID:CAPTURED!");
        else snprintf(hs_str, sizeof(hs_str), "NO HANDSHAKE");
        ssd1306_draw_string(2, CONTENT_Y + 30, hs_str, 1, true);
    }

    // Evil twin status info
    if (evil_twin_attack_get_status() == EVIL_TWIN_ATTACK_STATUS_ACTIVE) {
        const evil_twin_attack_status_info_t *et = evil_twin_attack_get_status_info();
        char et_str[22];
        snprintf(et_str, sizeof(et_str), "PKTS:%llu", et->packet_sent_2ghz);
        ssd1306_draw_string(2, CONTENT_Y + 40, et_str, 1, true);
    }

    for(int i=0; i<10; i++) {
        int h = 5 + (int)(5 * sin((tick + i) * 0.5));
        ssd1306_fill_rect(40 + i*5, 50 - h, 3, h, 1);
    }
    tick++;
    draw_status("SEL:MITM BACK:STOP");
}

/* ─── Passwords View ──────────────────────────────────────── */
static void load_passwords(void)
{
    passwords_loaded = false;
    passwords_line_count = 0;
    if (password_manager_get_passwords(passwords_buf, sizeof(passwords_buf)) != ESP_OK) {
        passwords_buf[0] = '\0';
        return;
    }
    passwords_loaded = true;
    // Parse line offsets
    int pos = 0;
    int line = 0;
    int len = strlen(passwords_buf);
    passwords_line_start[line++] = 0;
    while (pos < len && line < 64) {
        if (passwords_buf[pos] == '\n') {
            passwords_buf[pos] = '\0';
            if (pos + 1 < len) passwords_line_start[line++] = pos + 1;
        }
        pos++;
    }
    passwords_line_count = line;
}

static void render_passwords(void)
{
    draw_title("LOGS/KEYS");
    if (!passwords_loaded) {
        load_passwords();
    }
    if (passwords_line_count == 0) {
        draw_centered_string(30, "No passwords yet", 1, true);
        draw_status("BACK: Return");
        return;
    }
    ensure_visible(passwords_sel_idx, &passwords_scroll, passwords_line_count, 4);
    for (int i = 0; i < 4; i++) {
        int idx = i + passwords_scroll;
        if (idx >= passwords_line_count) break;
        int y = CONTENT_Y + i * 10;
        bool sel = (idx == passwords_sel_idx);
        if (sel) ssd1306_fill_rect(0, y - 1, DISP_W - 5, 9, true);
        char line[22];
        const char *entry = passwords_buf + passwords_line_start[idx];
        snprintf(line, sizeof(line), "%.20s", entry);
        ssd1306_draw_string(2, y, line, 1, !sel);
    }
    ui_draw_scrollbar(passwords_sel_idx, passwords_line_count, 4);
    draw_status("SEL:Verify BACK:Exit");
}

/* ─── AP Config ───────────────────────────────────────────── */
static void render_ap_config(void)
{
    draw_title("AP CONFIG");
    #define AP_CFG_VISIBLE 3
    ensure_visible(ap_config_sel, &ap_scroll, AP_CFG_COUNT, AP_CFG_VISIBLE);
    int count = AP_CFG_COUNT - ap_scroll;
    if (count > AP_CFG_VISIBLE) count = AP_CFG_VISIBLE;
    for (int i = 0; i < count; i++) {
        int idx = i + ap_scroll;
        int y = CONTENT_Y + i * 10;
        bool sel = (idx == ap_config_sel);
        if (sel) ssd1306_fill_rect(0, y - 1, DISP_W - 10, 9, true);
        if (idx == 0) {
            char buf[22];
            snprintf(buf, sizeof(buf), "SSID: %.12s", ap_edit_ssid);
            ssd1306_draw_string(2, y, buf, 1, !sel);
        } else if (idx == 1) {
            char buf[22];
            snprintf(buf, sizeof(buf), "PASS: %.12s", ap_edit_pass);
            ssd1306_draw_string(2, y, buf, 1, !sel);
        } else if (idx == 2) {
            char buf[22];
            snprintf(buf, sizeof(buf), "CHAN: %d", ap_edit_chan);
            ssd1306_draw_string(2, y, buf, 1, !sel);
        } else {
            ssd1306_draw_string(2, y, AP_CFG_ITEMS[idx], 1, !sel);
        }
    }
    ui_draw_scrollbar(ap_config_sel, AP_CFG_COUNT, AP_CFG_VISIBLE);
    draw_status("U/D:Nav SEL:Edit");
}

/* ─── AP Text Editor ──────────────────────────────────────── */
static void render_ap_edit_text(void)
{
    draw_title("EDIT TEXT");
    char display[22];
    int max_visible = 20;
    int offset = (ap_edit_pos >= max_visible) ? ap_edit_pos - max_visible + 1 : 0;
    int disp_len = ap_edit_len - offset;
    if (disp_len > max_visible) disp_len = max_visible;
    if (disp_len < 0) disp_len = 0;
    memcpy(display, ap_edit_buf + offset, disp_len);
    display[disp_len] = '\0';
    ssd1306_draw_string(2, 18, display, 1, true);
    // Cursor
    int cursor_x = 2 + (ap_edit_pos - offset) * 6;
    static int blink = 0;
    blink++;
    if ((blink / 5) % 2) ssd1306_draw_rect(cursor_x, 28, 6, 8, 1);
    // Character set indicator at bottom
    char cur_char[2] = {ap_edit_buf[ap_edit_pos] ? ap_edit_buf[ap_edit_pos] : '_', 0};
    ssd1306_draw_string(2, 38, "CHAR:", 1, true);
    ssd1306_draw_string(42, 38, cur_char, 2, true);
    draw_status("U/D:Char SEL:Next");
}

/* ─── Karma Scan ──────────────────────────────────────────── */
static void render_karma_scan(void)
{
    draw_title("KARMA SCAN");
    static int dots = 0;
    draw_centered_string(20, "Listening for", 1, true);
    draw_centered_string(28, "probe requests", 1, true);
    char dbuf[8];
    snprintf(dbuf, sizeof(dbuf), "%.*s", (dots/3) % 4 + 1, "....");
    draw_centered_string(40, dbuf, 1, true);
    dots++;

    // Show probe count  
    probe_request_list_t cur;
    wifi_sniffer_get_probes(&cur);
    char cnt[22];
    snprintf(cnt, sizeof(cnt), "Found: %d probes", cur.num_probes);
    ssd1306_draw_string(2, 48, cnt, 1, true);
    draw_status("SEL:View BACK:Stop");
}

static void render_karma_probes(void)
{
    draw_title("KARMA PROBES");
    wifi_sniffer_get_probes(&karma_probes);
    if (karma_probes.num_probes == 0) {
        draw_centered_string(30, "No probes found", 1, true);
        draw_status("BACK:Exit");
        return;
    }
    ensure_visible(karma_probe_idx, &karma_probe_idx, karma_probes.num_probes, 4);
    for (int i = 0; i < 4; i++) {
        int idx = i + karma_probe_idx;
        if (idx >= karma_probes.num_probes) break;
        // Show at most 2 per screen for more detail
        if (i >= 2) break;
        int y = CONTENT_Y + i * 18;
        bool sel = (idx == karma_probe_idx);
        if (sel) ssd1306_fill_rect(0, y - 1, DISP_W - 5, 17, true);
        char line[22];
        snprintf(line, sizeof(line), "%.16s", karma_probes.probes[idx].ssid);
        ssd1306_draw_string(2, y, line, 1, !sel);
        snprintf(line, sizeof(line), "%.8s RSSI:%d", karma_probes.probes[idx].vendor, karma_probes.probes[idx].rssi);
        ssd1306_draw_string(2, y + 9, line, 1, !sel);
    }
    ui_draw_scrollbar(karma_probe_idx, karma_probes.num_probes, 2);
    draw_status("SEL:Attack BACK:Exit");
}

static void render_karma_running(void)
{
    draw_title("KARMA ATTACK");
    karma_attack_status_t st = karma_attack_get_status();
    if (st == KARMA_ATTACK_STATUS_SOFTAP) {
        draw_centered_string(20, "Rogue AP Active", 1, true);
        wifi_sniffer_get_probes(&karma_probes);
        if (karma_probe_idx < karma_probes.num_probes) {
            char line[22];
            snprintf(line, sizeof(line), "SSID: %.12s", karma_probes.probes[karma_probe_idx].ssid);
            draw_centered_string(30, line, 1, true);
        }
    } else {
        draw_centered_string(25, "Starting...", 1, true);
    }
    draw_status("BACK:STOP");
}

/* ─── MITM Clients ────────────────────────────────────────── */
static void render_mitm_clients(void)
{
    draw_title("MITM CLIENTS");
    esp_err_t err = wifi_sniffer_get_clients(&mitm_client_list);
    if (err != ESP_OK || mitm_client_list.count == 0) {
        draw_centered_string(30, "No clients", 1, true);
        draw_status("BACK: Return");
        return;
    }
    ensure_visible(0, &mitm_client_scroll, mitm_client_list.count, 4);
    for (int i = 0; i < 4; i++) {
        int idx = i + mitm_client_scroll;
        if (idx >= mitm_client_list.count) break;
        int y = CONTENT_Y + i * 10;
        char line[22];
        snprintf(line, sizeof(line), "%02X:%02X:%02X:%02X:%02X:%02X",
                 mitm_client_list.client[idx].mac[0],
                 mitm_client_list.client[idx].mac[1],
                 mitm_client_list.client[idx].mac[2],
                 mitm_client_list.client[idx].mac[3],
                 mitm_client_list.client[idx].mac[4],
                 mitm_client_list.client[idx].mac[5]);
        ssd1306_draw_string(2, y, line, 1, true);
    }
    ui_draw_scrollbar(0, mitm_client_list.count, 4);
    char cnt[22]; snprintf(cnt, sizeof(cnt), "Total: %d", mitm_client_list.count);
    ssd1306_draw_string(2, STATUS_Y - 10, cnt, 1, true);
    draw_status("BACK: Return");
}

/* ─── Aircrack Verify ─────────────────────────────────────── */
static void render_aircrack(void)
{
    draw_title("VERIFY PWD");
    draw_centered_string(20, aircrack_result, 1, true);
    if (aircrack_timer > 0) {
        aircrack_timer--;
        if (aircrack_timer == 0) {
            current_mode = MODE_PASSWORDS;
        }
    }
    draw_status("Result (3s)");
}

/* ─── LED Control ─────────────────────────────────────────── */
static int led_theme = 0;
static const char *LED_THEMES[] = {
    "Rainbow", "Fade", "Police", "Random", "Knight",
    "Fire", "Ocean", "Strobe", "Heartbeat", "Matrix", "VU Meter"
};
#define LED_THEME_COUNT 11
static void render_led_control(void)
{
    draw_title("LED FX");
    char buf[22];
    snprintf(buf, sizeof(buf), "%d/%d %s", led_theme + 1, LED_THEME_COUNT, LED_THEMES[led_theme]);
    draw_centered_string(25, buf, 1, true);
    draw_status("U/D:Cycle");
}

static void render_music(void)
{
    draw_title("AUDIO PLAYER");
    if (music_player_is_playing()) {
        const char *name = music_player_get_track_name(music_player_get_current_track());
        ssd1306_draw_string(4, 18, "PLAYING:", 1, true);
        ssd1306_draw_string(4, 28, name, 1, true);
        int pos = music_player_get_position();
        int len = music_player_get_track_length();
        if (len > 0) {
            int p = (pos * 110) / len;
            ssd1306_draw_rect(4, 40, 114, 6, 1);
            ssd1306_fill_rect(6, 42, p > 110 ? 110 : p, 2, 1);
        }
    } else {
        draw_centered_string(30, "PLAYER STOPPED", 1, true);
    }
    draw_status("SEL: PLAY/PAUSE");
}

static void render_games(void)
{
    draw_title("GAME CENTER");
    #define GAME_VISIBLE 4
    ensure_visible(game_sel_idx, &game_scroll, GAME_LIST_COUNT, GAME_VISIBLE);
    int count = GAME_LIST_COUNT - game_scroll;
    if (count > GAME_VISIBLE) count = GAME_VISIBLE;
    for (int i = 0; i < count; i++) {
        int idx = i + game_scroll;
        int y = CONTENT_Y + 5 + i * 10;
        if (idx == game_sel_idx) {
            ssd1306_fill_rect(2, y-1, 120, 9, 1);
            ssd1306_draw_string(6, y, GAME_LIST[idx], 1, 0);
        } else {
            ssd1306_draw_string(6, y, GAME_LIST[idx], 1, 1);
        }
    }
    ui_draw_scrollbar(game_sel_idx, GAME_LIST_COUNT, GAME_VISIBLE);
    draw_status("SEL: LAUNCH");
}

static void render_drawing(void)
{
    draw_title("PIXEL CANVAS");
    int cw = 4, ch = 4;
    static int blink = 0; blink++;
    for (int gy = 0; gy < DRAW_GRID_H; gy++) {
        for (int gx = 0; gx < DRAW_GRID_W; gx++) {
            if (draw_buffer[gy][gx]) ssd1306_fill_rect(gx*cw, gy*ch + 12, cw, ch, 1);
            if (gx == draw_cursor_x && gy == draw_cursor_y && (blink % 10 < 5)) ssd1306_draw_rect(gx*cw, gy*ch + 12, cw, ch, 1);
        }
    }
    draw_status("SEL: TOGGLE");
}

static void render_fun(void)
{
    draw_title("FUN STUFF");
    if (fun_sub_mode == 0) {
        #define FUN_MENU_VISIBLE 4
        ensure_visible(fun_sel_idx, &fun_scroll, FUN_ITEM_COUNT, FUN_MENU_VISIBLE);
        int count = FUN_ITEM_COUNT - fun_scroll;
        if (count > FUN_MENU_VISIBLE) count = FUN_MENU_VISIBLE;
        for (int i = 0; i < count; i++) {
            int idx = i + fun_scroll;
            int y = CONTENT_Y + 2 + i * 10;
            bool sel = (idx == fun_sel_idx);
            if (sel) ssd1306_fill_rect(2, y-1, 120, 9, true);
            ssd1306_draw_string(6, y, fun_items[idx], 1, !sel);
        }
        ui_draw_scrollbar(fun_sel_idx, FUN_ITEM_COUNT, FUN_MENU_VISIBLE);
        draw_status("SEL: Open");
    } else if (fun_sub_mode == 1) {
        char ds[16]; snprintf(ds, sizeof(ds), "DICE: %d", dice_value);
        draw_centered_string(20, ds, 2, true);
        draw_centered_string(40, "SEL to roll", 1, true);
        draw_status("BACK: Menu");
    } else if (fun_sub_mode == 2) {
        draw_centered_string(25, fun_phrases[phrase_idx], 1, true);
        draw_centered_string(40, "SEL: Next", 1, true);
        draw_status("BACK: Menu");
    } else if (fun_sub_mode == 3) {
        int bars = 3 + (fun_anim_tick / 4) % 10;
        for (int i = 0; i < bars && i < 10; i++) {
            int h = 4 + (i * 4);
            ssd1306_fill_rect(4 + i*12, 30 - h/2, 8, h, true);
        }
        draw_centered_string(10, "COLOR FILL", 1, true);
        draw_status("BACK: Menu");
        led_fill(0, fun_anim_tick % 256, 255 - fun_anim_tick % 256);
        led_show();
    } else if (fun_sub_mode == 4) {
        static int flash = 0;
        flash++;
        if (flash % 10 < 5) led_fill(255, 255, 255);
        else led_fill(0, 0, 0);
        led_show();
        draw_centered_string(20, "LED FLASH", 1, true);
        draw_centered_string(35, "SEL: Speed", 1, true);
        draw_status("BACK: Menu");
    } else if (fun_sub_mode == 5) {
        int col = (fun_anim_tick / 3) % 128;
        int w = 1 + (fun_anim_tick / 2) % 20;
        ssd1306_fill_rect(col, 0, w, 64, true);
        draw_centered_string(28, "PATTERN", 1, false);
        draw_status("BACK: Menu");
    }
    fun_anim_tick++;
}

static void stop_all_attacks(void)
{
    attack_running = false;
    deauther_stop();
    evil_twin_stop_attack();
    karma_attack_stop();
    bt_jammer_stop();
    led_clear();
}

static void render_info(void)
{
    draw_title("SYSTEM INFO");
    char buf[32];
    snprintf(buf, sizeof(buf), "FW:  ESP32 WifiPhisher");
    ssd1306_draw_string(2, CONTENT_Y, buf, 1, true);
    uint32_t free_h = esp_get_free_heap_size();
    snprintf(buf, sizeof(buf), "Free Heap:  %d KB", (int)free_h / 1024);
    ssd1306_draw_string(2, CONTENT_Y + 10, buf, 1, true);
    uint32_t min_h = esp_get_minimum_free_heap_size();
    snprintf(buf, sizeof(buf), "Min Heap:  %d KB", (int)min_h / 1024);
    ssd1306_draw_string(2, CONTENT_Y + 20, buf, 1, true);
    uint32_t secs = esp_timer_get_time() / 1000000;
    snprintf(buf, sizeof(buf), "Uptime:  %lu s", (unsigned long)secs);
    ssd1306_draw_string(2, CONTENT_Y + 30, buf, 1, true);
    draw_status("BACK:  Exit");
}

static void render_timer(void)
{
    draw_title("CLOCK/TIMER");
    timer_mode_t mode = timer_get_mode();
    const char *mname = "STOPWATCH";
    if (mode == TIMER_COUNTDOWN) mname = "COUNTDOWN";
    else if (mode == TIMER_ALARM) mname = "ALARM";
    draw_centered_string(11, mname, 1, true);
    uint64_t elapsed_ms = timer_get_elapsed_ms();
    int secs_total = (int)(elapsed_ms / 1000);
    int mins = secs_total / 60;
    int secs = secs_total % 60;
    int tenths = (int)((elapsed_ms / 100) % 10);
    char buf[22];
    snprintf(buf, sizeof(buf), "%02d:%02d.%d", mins, secs, tenths);
    draw_centered_string(24, buf, 2, true);
    draw_centered_string(42, timer_is_running() ? "RUNNING" : "STOPPED", 1, true);
    draw_status("SEL:Start/Stop  UP:Reset");
}

static void update_display(void)
{
    ssd1306_clear();
    switch (current_mode) {
        case MODE_MAIN_MENU: render_main_menu(); break;
        case MODE_WIFI_MENU: render_wifi_menu(); break;
        case MODE_SCANNING: render_scanning(); break;
        case MODE_TARGET_LIST: render_target_list(); break;
        case MODE_TARGET_DETAIL: render_target_detail(); break;
        case MODE_ATTACK_TYPE_SELECT: render_attack_type_select(); break;
        case MODE_ATTACK_RUNNING: render_attack_running(); break;
        case MODE_BT_JAMMER: render_bt_jammer(); break;
        case MODE_PASSWORDS: render_passwords(); break;
        case MODE_LED_CONTROL: render_led_control(); break;
        case MODE_MUSIC: render_music(); break;
        case MODE_GAMES: render_games(); break;
        case MODE_TIMER: render_timer(); break;
        case MODE_INFO: render_info(); break;
        case MODE_DRAWING: render_drawing(); break;
        case MODE_FUN: render_fun(); break;
        case MODE_RADAR: render_radar(); break;
        case MODE_DASHBOARD: render_dashboard(); break;
        case MODE_KARMA_SCAN: render_karma_scan(); break;
        case MODE_KARMA_SHOW_PROBES: render_karma_probes(); break;
        case MODE_KARMA_RUNNING: render_karma_running(); break;
        case MODE_MITM_CLIENTS: render_mitm_clients(); break;
        case MODE_AP_CONFIG: render_ap_config(); break;
        case MODE_AP_EDIT_TEXT: render_ap_edit_text(); break;
        case MODE_AIRCRACK: render_aircrack(); break;
        default: render_main_menu(); break;
    }
    ssd1306_display();
}

static void handle_key(btn_key_t key)
{
    switch (current_mode) {
    case MODE_MAIN_MENU:
        if (key & BTN_UP) menu_idx = (menu_idx - 1 + MENU_COUNT) % MENU_COUNT;
        if (key & BTN_DOWN) menu_idx = (menu_idx + 1) % MENU_COUNT;
        if (key & BTN_SELECT) {
            switch (menu_idx) {
                case 0: current_mode = MODE_WIFI_MENU; wifi_scroll = 0; wifi_menu_idx = 0; break;
                case 1: current_mode = MODE_BT_JAMMER; break;
                case 2: current_mode = MODE_RADAR; break;
                case 3: current_mode = MODE_DASHBOARD; break;
                case 4: current_mode = MODE_PASSWORDS; passwords_loaded = false; break;
                case 5: current_mode = MODE_LED_CONTROL; break;
                case 6: current_mode = MODE_MUSIC; break;
                case 7: current_mode = MODE_GAMES; game_scroll = 0; game_sel_idx = 0; break;
                case 8: current_mode = MODE_TIMER; break;
                case 9: current_mode = MODE_AP_CONFIG; ap_scroll = 0; ap_config_sel = 0; break;
                case 10: current_mode = MODE_INFO; break;
                case 11: current_mode = MODE_DRAWING; break;
                case 12: current_mode = MODE_FUN; fun_scroll = 0; fun_sel_idx = 0; fun_sub_mode = 0; break;
            }
        }
        break;

    case MODE_WIFI_MENU:
        if (key & BTN_UP) wifi_menu_idx = (wifi_menu_idx - 1 + WIFI_MENU_COUNT) % WIFI_MENU_COUNT;
        if (key & BTN_DOWN) wifi_menu_idx = (wifi_menu_idx + 1) % WIFI_MENU_COUNT;
        if (key & BTN_SELECT) {
            if (wifi_menu_idx == 0) {
                wifi_sniffer_scan_fill_aps(); current_mode = MODE_TARGET_LIST;
            } else if (wifi_menu_idx == 1) {
                if (target_idx < scan_results.count) {
                    target_info_t tgt;
                    memcpy(tgt.bssid, scan_results.ap[target_idx].bssid, 6);
                    memcpy(tgt.ssid, scan_results.ap[target_idx].ssid, 32);
                    tgt.ssid[32] = '\0';
                    tgt.authmode = scan_results.ap[target_idx].authmode;
                    tgt.channel = scan_results.ap[target_idx].primary;
                    tgt.rssi = scan_results.ap[target_idx].rssi;
                    target_set(&tgt, TARGET_INFO_EVIL_TWIN);
                    evil_twin_start_attack(&tgt);
                    attack_running = true;
                    snprintf(status_msg, sizeof(status_msg), "Evil Twin: %.12s", tgt.ssid);
                    current_mode = MODE_ATTACK_RUNNING;
                }
            } else if (wifi_menu_idx == 2) {
                if (target_idx < scan_results.count) {
                    target_info_t tgt;
                    memcpy(tgt.bssid, scan_results.ap[target_idx].bssid, 6);
                    memcpy(tgt.ssid, scan_results.ap[target_idx].ssid, 32);
                    tgt.ssid[32] = '\0';
                    tgt.channel = scan_results.ap[target_idx].primary;
                    target_set(&tgt, TARGET_INFO_DEAUTHER);
                    deauther_start(&tgt, DEAUTHER_ATTACK_BROADCAST_FLOOD);
                    attack_running = true;
                    snprintf(status_msg, sizeof(status_msg), "Flood: %.12s", tgt.ssid);
                    current_mode = MODE_ATTACK_RUNNING;
                }
            } else if (wifi_menu_idx == 3) {
                karma_attack_probes_scan_start();
                current_mode = MODE_KARMA_SCAN;
            } else {
                current_mode = MODE_MAIN_MENU;
            }
        }
        if (key & BTN_BACK) current_mode = MODE_MAIN_MENU;
        break;

    case MODE_BT_JAMMER:
        if (key & BTN_SELECT) {
            attack_running = !attack_running;
            if (attack_running) { bt_jammer_start(BT_ATTACK_BLE_JAM); snprintf(status_msg, sizeof(status_msg), "BLE JAMMING"); }
            else { bt_jammer_stop(); }
        }
        if (key & BTN_BACK) { attack_running = false; bt_jammer_stop(); current_mode = MODE_MAIN_MENU; }
        break;

    case MODE_RADAR:
        if (key & BTN_BACK) { current_mode = MODE_MAIN_MENU; led_clear(); }
        break;

    case MODE_DASHBOARD:
        if (key & BTN_BACK) current_mode = MODE_MAIN_MENU;
        break;

    case MODE_PASSWORDS:
        if (key & BTN_UP) passwords_sel_idx = (passwords_sel_idx - 1 + passwords_line_count) % passwords_line_count;
        if (key & BTN_DOWN) passwords_sel_idx = (passwords_sel_idx + 1) % passwords_line_count;
        if (key & BTN_SELECT) {
            if (passwords_line_count > 0 && passwords_sel_idx < passwords_line_count) {
                const char *entry = passwords_buf + passwords_line_start[passwords_sel_idx];
                snprintf(aircrack_result, sizeof(aircrack_result), "SELECT: %.12s", entry);
                aircrack_timer = 100;
                current_mode = MODE_AIRCRACK;
            }
        }
        if (key & BTN_BACK) current_mode = MODE_MAIN_MENU;
        break;

    case MODE_LED_CONTROL:
        if (key & BTN_UP) led_theme = (led_theme + 1) % LED_THEME_COUNT;
        if (key & BTN_DOWN) led_theme = (led_theme - 1 + LED_THEME_COUNT) % LED_THEME_COUNT;
        if (key & BTN_BACK) { current_mode = MODE_MAIN_MENU; }
        break;

    case MODE_MUSIC:
        if (key & BTN_SELECT) {
            if (music_player_is_playing()) music_player_pause();
            else music_player_play(music_player_get_current_track());
        }
        if (key & BTN_UP) music_player_next();
        if (key & BTN_DOWN) music_player_previous();
        if (key & BTN_BACK) { music_player_stop(); current_mode = MODE_MAIN_MENU; }
        break;

    case MODE_GAMES:
        if (key & BTN_UP) game_sel_idx = (game_sel_idx - 1 + GAME_LIST_COUNT) % GAME_LIST_COUNT;
        if (key & BTN_DOWN) game_sel_idx = (game_sel_idx + 1) % GAME_LIST_COUNT;
        if (key & BTN_SELECT) {
            if (game_sel_idx == GAME_LIST_COUNT - 1) current_mode = MODE_MAIN_MENU;
            else game_engine_start(game_sel_idx);
        }
        if (key & BTN_BACK) current_mode = MODE_MAIN_MENU;
        break;

    case MODE_TIMER:
        if (key & BTN_SELECT) {
            if (timer_is_running()) timer_stop();
            else timer_start(timer_get_mode());
        }
        if (key & BTN_UP) timer_reset();
        if (key & BTN_DOWN) {
            timer_mode_t m = (timer_get_mode() + 1) % 3;
            timer_reset();
            timer_start(m);
        }
        if (key & BTN_BACK) { timer_stop(); current_mode = MODE_MAIN_MENU; }
        break;

    case MODE_AP_CONFIG:
        if (key & BTN_UP) ap_config_sel = (ap_config_sel - 1 + AP_CFG_COUNT) % AP_CFG_COUNT;
        if (key & BTN_DOWN) ap_config_sel = (ap_config_sel + 1) % AP_CFG_COUNT;
        if (key & BTN_SELECT) {
            if (ap_config_sel == 0) {
                strncpy(ap_edit_buf, ap_edit_ssid, sizeof(ap_edit_buf)-1);
                ap_edit_len = strlen(ap_edit_ssid);
                ap_edit_pos = 0; ap_edit_field = 0;
                current_mode = MODE_AP_EDIT_TEXT;
            } else if (ap_config_sel == 1) {
                strncpy(ap_edit_buf, ap_edit_pass, sizeof(ap_edit_buf)-1);
                ap_edit_len = strlen(ap_edit_pass);
                ap_edit_pos = 0; ap_edit_field = 1;
                current_mode = MODE_AP_EDIT_TEXT;
            } else if (ap_config_sel == 2) {
                ap_edit_chan = (ap_edit_chan % 13) + 1;
            } else if (ap_config_sel == 3) {
                snprintf(status_msg, sizeof(status_msg), "AP  Restarting...");
                esp_restart();
            } else {
                current_mode = MODE_MAIN_MENU;
            }
        }
        if (key & BTN_BACK) current_mode = MODE_MAIN_MENU;
        break;

    case MODE_AP_EDIT_TEXT:
        if (key & BTN_UP) {
            int ci = 0;
            for (int i = 0; i < AP_CHARSET_LEN; i++) {
                if (AP_CHARSET[i] == ap_edit_buf[ap_edit_pos]) { ci = i; break; }
            }
            ci = (ci + 1) % AP_CHARSET_LEN;
            ap_edit_buf[ap_edit_pos] = AP_CHARSET[ci];
            if (ap_edit_pos >= ap_edit_len) ap_edit_len = ap_edit_pos + 1;
        }
        if (key & BTN_DOWN) {
            int ci = 0;
            for (int i = 0; i < AP_CHARSET_LEN; i++) {
                if (AP_CHARSET[i] == ap_edit_buf[ap_edit_pos]) { ci = i; break; }
            }
            ci = (ci - 1 + AP_CHARSET_LEN) % AP_CHARSET_LEN;
            ap_edit_buf[ap_edit_pos] = AP_CHARSET[ci];
            if (ap_edit_pos >= ap_edit_len) ap_edit_len = ap_edit_pos + 1;
        }
        if (key & BTN_SELECT) {
            ap_edit_pos++;
            if (ap_edit_pos >= 32 || ap_edit_pos >= (int)sizeof(ap_edit_buf)-1) {
                ap_edit_buf[ap_edit_pos] = '\0';
                if (ap_edit_field == 0) strncpy(ap_edit_ssid, ap_edit_buf, sizeof(ap_edit_ssid)-1);
                else strncpy(ap_edit_pass, ap_edit_buf, sizeof(ap_edit_pass)-1);
                current_mode = MODE_AP_CONFIG;
            }
        }
        if (key & BTN_BACK) {
            ap_edit_buf[ap_edit_pos] = '\0';
            if (ap_edit_field == 0) strncpy(ap_edit_ssid, ap_edit_buf, sizeof(ap_edit_ssid)-1);
            else strncpy(ap_edit_pass, ap_edit_buf, sizeof(ap_edit_pass)-1);
            current_mode = MODE_AP_CONFIG;
        }
        break;

    case MODE_INFO:
        if (key & BTN_BACK) current_mode = MODE_MAIN_MENU;
        break;

    case MODE_DRAWING:
        if (key & BTN_UP) draw_cursor_y = (draw_cursor_y - 1 + DRAW_GRID_H) % DRAW_GRID_H;
        if (key & BTN_DOWN) draw_cursor_y = (draw_cursor_y + 1) % DRAW_GRID_H;
        if (key & BTN_LEFT) draw_cursor_x = (draw_cursor_x - 1 + DRAW_GRID_W) % DRAW_GRID_W;
        if (key & BTN_RIGHT) draw_cursor_x = (draw_cursor_x + 1) % DRAW_GRID_W;
        if (key & BTN_SELECT) draw_buffer[draw_cursor_y][draw_cursor_x] ^= 1;
        if (key & BTN_BACK) current_mode = MODE_MAIN_MENU;
        break;

    case MODE_FUN:
        if (key & BTN_BACK) {
            if (fun_sub_mode != 0) { fun_sub_mode = 0; }
            else current_mode = MODE_MAIN_MENU;
        }
        if (fun_sub_mode == 0) {
            if (key & BTN_UP) fun_sel_idx = (fun_sel_idx - 1 + FUN_ITEM_COUNT) % FUN_ITEM_COUNT;
            if (key & BTN_DOWN) fun_sel_idx = (fun_sel_idx + 1) % FUN_ITEM_COUNT;
            if (key & BTN_SELECT) {
                if (fun_sel_idx == 0) { fun_sub_mode = 1; dice_value = 1; }
                else if (fun_sel_idx == 1) { fun_sub_mode = 2; }
                else if (fun_sel_idx == 2) { fun_sub_mode = 3; }
                else if (fun_sel_idx == 3) { fun_sub_mode = 4; }
                else if (fun_sel_idx == 4) { fun_sub_mode = 5; }
                else current_mode = MODE_MAIN_MENU;
            }
        } else if (fun_sub_mode == 1) {
            if (key & BTN_SELECT) dice_value = (esp_random() % 6) + 1;
        } else if (fun_sub_mode == 2) {
            if (key & BTN_SELECT) phrase_idx = (phrase_idx + 1) % FUN_PHRASE_COUNT;
        } else if (fun_sub_mode == 4) {
            if (key & BTN_SELECT) {
                static int flash_speed = 10;
                flash_speed = (flash_speed % 20) + 3;
            }
        }
        break;

    case MODE_TARGET_LIST:
        if (scan_results.count == 0) break;
        if (key & BTN_UP) target_idx = (target_idx - 1 + scan_results.count) % scan_results.count;
        if (key & BTN_DOWN) target_idx = (target_idx + 1) % scan_results.count;
        if (key & BTN_SELECT) current_mode = MODE_TARGET_DETAIL;
        if (key & BTN_BACK) current_mode = MODE_MAIN_MENU;
        break;

    case MODE_TARGET_DETAIL:
        if (key & BTN_SELECT) current_mode = MODE_ATTACK_TYPE_SELECT;
        if (key & BTN_BACK) current_mode = MODE_TARGET_LIST;
        break;

    case MODE_ATTACK_TYPE_SELECT:
        if (key & BTN_UP) attack_type_idx = (attack_type_idx - 1 + NUM_ATTACK_TYPES) % NUM_ATTACK_TYPES;
        if (key & BTN_DOWN) attack_type_idx = (attack_type_idx + 1) % NUM_ATTACK_TYPES;
        if (key & BTN_SELECT) {
            if (target_idx < scan_results.count) {
                stop_all_attacks();
                wifi_sniffer_scan_fill_aps();
                wifi_sniffer_get_aps(&scan_results);
                if (target_idx < scan_results.count) {
                    target_info_t tgt;
                    memcpy(tgt.bssid, scan_results.ap[target_idx].bssid, 6);
                    memcpy(tgt.ssid, scan_results.ap[target_idx].ssid, 32);
                    tgt.ssid[32] = '\0';
                    tgt.authmode = scan_results.ap[target_idx].authmode;
                    tgt.channel = scan_results.ap[target_idx].primary;
                    tgt.rssi = scan_results.ap[target_idx].rssi;
                    target_set(&tgt, TARGET_INFO_DEAUTHER);
                    deauther_start(&tgt, (deauther_attack_type_t)attack_type_idx);
                    attack_running = true;
                    snprintf(status_msg, sizeof(status_msg), "Atk: %s", ATTACK_TYPE_NAMES[attack_type_idx]);
                    current_mode = MODE_ATTACK_RUNNING;
                }
            }
        }
        if (key & BTN_BACK) current_mode = MODE_TARGET_DETAIL;
        break;

    case MODE_ATTACK_RUNNING:
        if (key & BTN_SELECT) {
            current_mode = MODE_MITM_CLIENTS;
        }
        if (key & BTN_BACK) {
            stop_all_attacks();
            current_mode = MODE_MAIN_MENU;
        }
        break;

    case MODE_KARMA_SCAN:
        if (key & BTN_SELECT) { current_mode = MODE_KARMA_SHOW_PROBES; }
        if (key & BTN_BACK) { karma_attack_probes_scan_stop(); current_mode = MODE_MAIN_MENU; }
        break;

    case MODE_KARMA_SHOW_PROBES:
        if (key & BTN_UP) karma_probe_idx = (karma_probe_idx - 1 + karma_probes.num_probes) % karma_probes.num_probes;
        if (key & BTN_DOWN) karma_probe_idx = (karma_probe_idx + 1) % karma_probes.num_probes;
        if (key & BTN_SELECT) {
            wifi_sniffer_get_probes(&karma_probes);
            if (karma_probe_idx < karma_probes.num_probes) {
                target_info_t tgt;
                memcpy(tgt.bssid, karma_probes.probes[karma_probe_idx].mac, 6);
                memcpy(tgt.ssid, karma_probes.probes[karma_probe_idx].ssid, 32);
                tgt.ssid[32] = '\0';
                target_set(&tgt, TARGET_INFO_KARMA_ATTACK);
                karma_attack_set_target(&tgt);
                current_mode = MODE_KARMA_RUNNING;
            }
        }
        if (key & BTN_BACK) { current_mode = MODE_KARMA_SCAN; }
        break;

    case MODE_KARMA_RUNNING:
        if (key & BTN_BACK) { karma_attack_stop(); current_mode = MODE_MAIN_MENU; }
        break;

    case MODE_MITM_CLIENTS:
        if (key & BTN_UP) mitm_client_scroll = (mitm_client_scroll > 0) ? mitm_client_scroll - 1 : 0;
        if (key & BTN_DOWN) mitm_client_scroll++;
        if (key & BTN_BACK) { current_mode = MODE_ATTACK_RUNNING; }
        break;

    default: break;
    }
}


/* ─── Main UI task ───────────────────────────────────────── */
static void ui_task(void *pvParameters)
{
    ssd1306_init(OLED_SDA_PIN, OLED_SCL_PIN);
    ssd1306_set_invert(true); /* swap white/black for white background */
    keypad_init();
    hardware_init();
    music_player_init();
    led_patterns_init();
    timer_system_init();
    game_engine_init();
    bt_attacks_init();
    pet_init();

    /* Animated Boot SPLASH */
    current_mode = MODE_BOOT_SPLASH;
    for (int y = -20; y <= 20; y += 4) {
        ssd1306_clear(); draw_centered_string(y, "MADE BY", 1, true);
        ssd1306_display(); vTaskDelay(pdMS_TO_TICKS(40));
    }
    for (int x = -64; x <= 0; x += 8) {
        ssd1306_clear(); draw_centered_string(20, "MADE BY", 1, true);
        ssd1306_draw_string((DISP_W - 5*16)/2 + x, 40, "TALHA", 2, true);
        ssd1306_display(); vTaskDelay(pdMS_TO_TICKS(40));
    }
    
    ssd1306_clear();
    ssd1306_draw_bitmap((SSD1306_WIDTH - 96) / 2, 0, talha_bitmap, 96, 64, false);
    ssd1306_display(); vTaskDelay(pdMS_TO_TICKS(2000));

    current_mode = MODE_MAIN_MENU;
    update_display();

    bool disp_dirty = false;
    while (1) {
        btn_key_t key = btn_scan();
        if (key != BTN_NONE) { disp_dirty = true; handle_key(key); if (game_engine_is_running()) game_engine_handle_input(key); }
        
        if (game_engine_is_running() && btn_is_pressed(BTN_SELECT)) {
            uint32_t now = xTaskGetTickCount() * portTICK_PERIOD_MS;
            if (game_exit_held_time == 0) game_exit_held_time = now;
            else if (now - game_exit_held_time > 1000) { game_engine_stop(); current_mode = MODE_MAIN_MENU; led_clear(); disp_dirty = true; }
        } else game_exit_held_time = 0;
        
        if (game_engine_is_running()) { game_engine_update(); game_engine_render(); }
        else {
            music_player_update(); led_patterns_update();
            bool needs_anim = (current_mode == MODE_BT_JAMMER || current_mode == MODE_ATTACK_RUNNING || current_mode == MODE_SCANNING || current_mode == MODE_RADAR || current_mode == MODE_DASHBOARD || current_mode == MODE_KARMA_SCAN || current_mode == MODE_MUSIC || current_mode == MODE_LED_CONTROL || current_mode == MODE_FUN || current_mode == MODE_TIMER);
            if (disp_dirty || needs_anim) { update_display(); disp_dirty = false; }
        }
        vTaskDelay(pdMS_TO_TICKS(30));
    }
}

void standalone_ui_start(void)
{
    xTaskCreate(ui_task, "ui_task", 8192, NULL, 3, NULL);
}
