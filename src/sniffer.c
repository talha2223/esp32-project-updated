#include <esp_err.h>
#include <esp_wifi.h>
#include <esp_log.h>
#include <esp_timer.h>
#include <string.h>
#include "sniffer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

static const char *TAG = "SNIFFER";
static aps_info_t scan_results;
static probe_request_list_t probe_results;
static bool sniffing_active = false;
static uint8_t filtered_bssid[6];
static bool bssid_filter_enabled = false;

/* RSSI tracking for Graph */
#define RSSI_HISTORY_SIZE 128
static int8_t target_rssi_history[RSSI_HISTORY_SIZE];
static int history_idx = 0;

/* Handshake tracking */
static handshake_info_list_t handshakes = {0};
/* Semaphore for handshake list access - init at compile time */
static SemaphoreHandle_t hs_mutex = NULL;

/* Client tracking */
static client_list_t tracked_clients = {0};
static SemaphoreHandle_t cl_mutex = NULL;

static const char* get_vendor_name(uint8_t *mac)
{
    if (mac[0] == 0x00 && mac[1] == 0x16 && mac[2] == 0xEA) return "Apple";
    if (mac[0] == 0x24 && mac[1] == 0x05 && mac[2] == 0x0F) return "Xiaomi";
    if (mac[0] == 0xAC && mac[1] == 0x50 && mac[2] == 0xDE) return "Samsung";
    if (mac[0] == 0x3C && mac[1] == 0xA0 && mac[2] == 0x67) return "Liteon";
    if (mac[0] == 0x84 && mac[1] == 0xF3 && mac[2] == 0xEB) return "TP-Link";
    if (mac[0] == 0x00 && mac[1] == 0x0C && mac[2] == 0x29) return "VMware";
    if (mac[0] == 0x00 && mac[1] == 0x17 && mac[2] == 0xF2) return "Apple";
    if (mac[0] == 0xD8 && mac[1] == 0x30 && mac[2] == 0x62) return "Huawei";
    if (mac[0] == 0xA4 && mac[1] == 0x77 && mac[2] == 0x33) return "Google";
    return "Unknown";
}

static void track_client(const uint8_t *sta_mac, const uint8_t *bssid)
{
    if (cl_mutex == NULL) return;
    if (xSemaphoreTake(cl_mutex, pdMS_TO_TICKS(10)) != pdTRUE) return;

    for (int i = 0; i < tracked_clients.count; i++) {
        if (memcmp(tracked_clients.client[i].mac, sta_mac, 6) == 0) {
            memcpy(tracked_clients.client[i].bssid, bssid, 6);
            xSemaphoreGive(cl_mutex);
            return;
        }
    }
    if (tracked_clients.count < MAX_CLIENTS) {
        memcpy(tracked_clients.client[tracked_clients.count].mac, sta_mac, 6);
        memcpy(tracked_clients.client[tracked_clients.count].bssid, bssid, 6);
        tracked_clients.count++;
    }
    xSemaphoreGive(cl_mutex);
}

static int find_handshake_slot(const uint8_t *bssid, const uint8_t *sta_mac)
{
    for (int i = 0; i < handshakes.count; i++) {
        if (memcmp(handshakes.handshake[i].bssid, bssid, 6) == 0 &&
            memcmp(handshakes.handshake[i].mac_sta, sta_mac, 6) == 0) {
            return i;
        }
    }
    return -1;
}

static int alloc_handshake_slot(const uint8_t *bssid, const uint8_t *sta_mac)
{
    int slot = find_handshake_slot(bssid, sta_mac);
    if (slot >= 0) return slot;

    if (handshakes.count < MAX_HANDSHAKE_NUM) {
        slot = handshakes.count;
        handshakes.count++;
        memset(&handshakes.handshake[slot], 0, sizeof(handshake_info_t));
        memcpy(handshakes.handshake[slot].bssid, bssid, 6);
        memcpy(handshakes.handshake[slot].mac_sta, sta_mac, 6);
        return slot;
    }
    return -1;
}

static void process_eapol_frame(const uint8_t *payload, uint16_t len, const uint8_t *bssid,
                                 const uint8_t *sta_mac, int8_t rssi, uint8_t channel)
{
    if (hs_mutex == NULL) return;
    if (xSemaphoreTake(hs_mutex, pdMS_TO_TICKS(10)) != pdTRUE) return;

    // EAPOL header: Version(1) + Type(1) + Length(2)
    // EAPOL-Key Type = 3
    if (len < 4) { xSemaphoreGive(hs_mutex); return; }
    if (payload[1] != 3) { xSemaphoreGive(hs_mutex); return; } // Not EAPOL-Key

    uint16_t eapol_key_len = (payload[2] << 8) | payload[3];
    if (eapol_key_len > len - 4) { xSemaphoreGive(hs_mutex); return; }

    // EAPOL-Key body starts at offset 4
    uint8_t *key_data = (uint8_t *)payload + 4;
    uint16_t key_body_len = eapol_key_len;

    if (key_body_len < 2) { xSemaphoreGive(hs_mutex); return; }

    uint8_t key_desc = key_data[0]; // Key Descriptor Type
    uint16_t key_info = (key_data[1] << 8) | key_data[2]; // Key Info

    int key_type = (key_info >> 3) & 1; // bit 3: Pairwise/Group
    int ack = (key_info >> 7) & 1;      // bit 7: Ack
    int install = (key_info >> 6) & 1;  // bit 6: Install

    // Determine message number from Key Info flags
    // Msg 1: Ack=1, Install=0, Key Type=Pwise
    // Msg 2: Ack=0, Install=0, MIC=1, Key Type=Pwise
    // Msg 3: Ack=1, Install=1, MIC=1, Key Type=Pwise
    // Msg 4: Ack=0, Install=0, MIC=1, Key Type=Pwise (secure=1)

    int slot = alloc_handshake_slot(bssid, sta_mac);
    if (slot < 0) { xSemaphoreGive(hs_mutex); return; }

    handshake_info_t *hs = &handshakes.handshake[slot];
    hs->key_decriptor_version = key_desc;

    // Check for PMKID in msg 1 (WPA2 only)
    // PMKID is in the Key Data field
    if (ack && !install && key_type) {
        // Likely Message 1 - store anonce and check for PMKID
        if (key_body_len >= 45) {
            memcpy(hs->anonce, &key_data[13], 32);
            hs->last_m1_timestamp = esp_timer_get_time();

            // Check Key Data for PMKID
            uint16_t key_data_len = (key_data[77] << 8) | key_data[78];
            if (key_data_len > 0 && key_body_len >= 79 + key_data_len) {
                uint8_t *kd = &key_data[79];
                uint16_t kd_remaining = key_data_len;
                // Parse IE in Key Data - look for PMKID (vendor specific 0xDD, type 4)
                while (kd_remaining >= 2) {
                    uint8_t ie_id = kd[0];
                    uint8_t ie_len = kd[1];
                    if (ie_len > kd_remaining - 2) break;
                    if (ie_id == 0xDD && ie_len >= 20) {
                        // Vendor specific - check if PMKID (OUI 0x00-0x0F-0xAC, type 4)
                        if (kd[2] == 0x00 && kd[3] == 0x0F && kd[4] == 0xAC && kd[5] == 0x04) {
                            memcpy(hs->pmkid, &kd[6], 16);
                            hs->pmkid_captured = true;
                        }
                    }
                    kd += 2 + ie_len;
                    kd_remaining -= 2 + ie_len;
                }
            }
        }
    }

    // Check for Message 2 (SNonce from client)
    if (!ack && !install) {
        int mic_set = (key_info >> 0) & 1; // bit 0: MIC
        int secure = (key_info >> 4) & 1;  // bit 4: Secure

        if (key_type && !secure) {
            // Message 2 - store snonce
            if (key_body_len >= 45) {
                memcpy(hs->snonce, &key_data[13], 32);
                // Calculate eapol frame start for MIC verification later
                // For now just flag that we have msg 2
            }
        } else if (key_type && secure && mic_set) {
            // Message 4
            hs->handshake_captured = true;
        }
    }

    // Message 3 (from AP, with MIC)
    if (ack && install) {
        int mic_set = (key_info >> 0) & 1;
        if (mic_set && key_type) {
            // Store the full EAPOL frame for MIC verification
            uint16_t eapol_start = 0;
            // Find the actual EAPOL start in the payload
            // Skip 802.11 header (24 bytes) + LLC/SNAP (8 bytes)
            // We already receive the EAPOL frame body starting from Version byte
            // Store from Version byte
            hs->eapol_len = (len < sizeof(hs->eapol)) ? len : sizeof(hs->eapol);
            memcpy(hs->eapol, payload, hs->eapol_len);

            // Extract MIC from key data offset 77-92
            if (key_body_len >= 92) {
                memcpy(hs->mic, &key_data[77], 16);
            }

            // If we have nonce from msg 1, we have a full handshake
            bool has_anonce = false;
            for (int i = 0; i < 32; i++) {
                if (hs->anonce[i] != 0) { has_anonce = true; break; }
            }
            if (has_anonce) {
                memcpy(hs->anonce, &key_data[13], 32);
                hs->handshake_captured = true;
            }
        }
    }

    xSemaphoreGive(hs_mutex);
}

static void sniffer_cb(void *buf, wifi_promiscuous_pkt_type_t type) {
    wifi_promiscuous_pkt_t *pkt = (wifi_promiscuous_pkt_t *)buf;
    uint8_t *payload = pkt->payload;
    uint16_t len = pkt->rx_ctrl.sig_len;

    if (len < 24) return;

    uint8_t fc0 = payload[0];
    uint8_t fc1 = payload[1];
    uint8_t frame_type = (fc0 >> 2) & 3;
    uint8_t frame_subtype = (fc0 >> 4) & 0x0F;
    uint8_t to_ds = (fc1 >> 0) & 1;
    uint8_t from_ds = (fc1 >> 1) & 1;

    // Probe Request (type 0, subtype 4)
    if (frame_type == 0 && frame_subtype == 4) {
        uint8_t *src_mac = &payload[10];

        char ssid[33] = {0};
        if (len >= 26 && payload[24] == 0x00) {
            uint8_t ssid_len = payload[25];
            if (ssid_len > 0 && ssid_len <= 32 && (uint16_t)26 + ssid_len <= len) {
                memcpy(ssid, &payload[26], ssid_len);
            }
        }

        bool found = false;
        for (int i = 0; i < probe_results.num_probes; i++) {
            if (memcmp(probe_results.probes[i].mac, src_mac, 6) == 0 &&
                strcmp(probe_results.probes[i].ssid, ssid) == 0) {
                probe_results.probes[i].rssi = pkt->rx_ctrl.rssi;
                found = true;
                break;
            }
        }

        if (!found && probe_results.num_probes < MAX_PROBE_REQ) {
            memcpy(probe_results.probes[probe_results.num_probes].mac, src_mac, 6);
            strncpy(probe_results.probes[probe_results.num_probes].ssid, ssid, 32);
            strncpy(probe_results.probes[probe_results.num_probes].vendor, get_vendor_name(src_mac), 15);
            probe_results.probes[probe_results.num_probes].rssi = pkt->rx_ctrl.rssi;
            probe_results.probes[probe_results.num_probes].channel = pkt->rx_ctrl.channel;
            probe_results.num_probes++;
        }
    }

    // Beacon frame (0x80) for RSSI Graph
    if (frame_type == 0 && frame_subtype == 8) {
        if (bssid_filter_enabled) {
            uint8_t *bssid = &payload[10];
            if (memcmp(bssid, filtered_bssid, 6) == 0) {
                target_rssi_history[history_idx] = pkt->rx_ctrl.rssi;
                history_idx = (history_idx + 1) % RSSI_HISTORY_SIZE;
            }
        }
    }

    // Association Request (type 0, subtype 0) for client tracking
    if (frame_type == 0 && frame_subtype == 0) {
        uint8_t *sta_mac = &payload[10];
        uint8_t *bssid = &payload[16];
        track_client(sta_mac, bssid);
    }

    // (Re)Association Response (type 0, subtype 1)
    if (frame_type == 0 && frame_subtype == 1) {
        uint8_t *bssid = &payload[10];
        uint8_t *sta_mac = &payload[4];
        if (len >= 28 && payload[26] == 0xC0) { // Status success
            track_client(sta_mac, bssid);
        }
    }

    // Data frames (type 2) - used for client tracking and EAPOL detection
    if (frame_type == 2) {
        uint8_t addr1[6], addr2[6], addr3[6];
        memcpy(addr1, &payload[4], 6);
        memcpy(addr2, &payload[10], 6);
        memcpy(addr3, &payload[16], 6);

        // Track client<->AP pairs
        if (to_ds && from_ds == 0) {
            // STA -> AP: addr1 = BSSID, addr2 = STA
            track_client(addr2, addr1);
        } else if (from_ds && to_ds == 0) {
            // AP -> STA: addr1 = STA, addr2 = BSSID
            track_client(addr1, addr2);
        }

        // Check for LLC/SNAP + EAPOL
        uint16_t header_len = 24;
        uint8_t qos = (fc0 & 0x80) ? 1 : 0; // Bit 7 of FC byte 0 indicates QoS subfield
        if (qos) header_len += 2;

        if (len >= header_len + 8) {
            uint8_t *llc = &payload[header_len];
            // LLC/SNAP: DSAP=0xAA, SSAP=0xAA, CTRL=0x03, OUI=0x00-0x00-0x00
            if (llc[0] == 0xAA && llc[1] == 0xAA && llc[2] == 0x03) {
                uint16_t ethertype = (llc[6] << 8) | llc[7];
                if (ethertype == 0x888E) {
                    // EAPOL frame
                    const uint8_t *eapol = &payload[header_len + 8];
                    uint16_t eapol_remaining = len - header_len - 8;
                    const uint8_t *bssid = to_ds ? addr1 : addr2;
                    const uint8_t *sta = to_ds ? addr2 : addr1;

                    process_eapol_frame(eapol, eapol_remaining, bssid, sta,
                                        pkt->rx_ctrl.rssi, pkt->rx_ctrl.channel);
                }
            }
        }
    }
}

esp_err_t wifi_start_sniffing(void) {
    if (sniffing_active) return ESP_OK;

    if (hs_mutex == NULL) {
        hs_mutex = xSemaphoreCreateMutex();
    }
    if (cl_mutex == NULL) {
        cl_mutex = xSemaphoreCreateMutex();
    }

    wifi_promiscuous_filter_t filter = {
        .filter_mask = WIFI_PROMIS_FILTER_MASK_ALL
    };
    esp_wifi_set_promiscuous_filter(&filter);
    esp_wifi_set_promiscuous_rx_cb(sniffer_cb);
    esp_wifi_set_promiscuous(true);

    sniffing_active = true;
    ESP_LOGI(TAG, "Sniffer started");
    return ESP_OK;
}

esp_err_t wifi_stop_sniffing(void) {
    if (!sniffing_active) return ESP_OK;
    esp_wifi_set_promiscuous(false);
    sniffing_active = false;
    ESP_LOGI(TAG, "Sniffer stopped");
    return ESP_OK;
}

void wifi_sniffer_set_bssid_filter(uint8_t *bssid) {
    if (bssid) {
        memcpy(filtered_bssid, bssid, 6);
        bssid_filter_enabled = true;
        memset(target_rssi_history, -100, sizeof(target_rssi_history));
    } else {
        bssid_filter_enabled = false;
    }
}

esp_err_t wifi_sniffer_get_probes(probe_request_list_t *out) {
    if (!out) return ESP_ERR_INVALID_ARG;
    *out = probe_results;
    return ESP_OK;
}

int8_t* wifi_sniffer_get_rssi_history(void) {
    return target_rssi_history;
}

int wifi_sniffer_get_history_idx(void) {
    return history_idx;
}

esp_err_t wifi_sniffer_get_aps(aps_info_t *out) {
    if (!out) return ESP_ERR_INVALID_ARG;
    *out = scan_results;
    return ESP_OK;
}

uint8_t wifi_sniffer_get_aps_count(void) {
    return scan_results.count;
}

esp_err_t wifi_sniffer_scan_fill_aps(void) {
    wifi_scan_config_t scan_config = {
        .ssid = NULL,
        .bssid = NULL,
        .channel = 0,
        .show_hidden = true
    };

    ESP_LOGI(TAG, "Starting Wi-Fi scan...");
    esp_wifi_scan_start(&scan_config, true);

    uint16_t ap_count = 0;
    esp_wifi_scan_get_ap_num(&ap_count);
    if (ap_count > MAX_AP) ap_count = MAX_AP;

    scan_results.count = ap_count;
    esp_wifi_scan_get_ap_records(&ap_count, scan_results.ap);

    ESP_LOGI(TAG, "Scan complete, found %d APs", ap_count);
    return ESP_OK;
}

void wifi_sniffer_set_fine_filter(int type, uint32_t subtype, uint8_t channel) {}
esp_err_t wifi_sniffer_start_channel_hopping(uint8_t channel) { return ESP_OK; }
esp_err_t wifi_sniffer_stop_channel_hopping(void) { return ESP_OK; }
void wifi_sniffer_start_packet_analyzer(bool start) {}

esp_err_t wifi_sniffer_get_handshake_for_target(const uint8_t *bssid, const uint8_t *client_mac, handshake_info_t *out) {
    if (!bssid || !out) return ESP_ERR_INVALID_ARG;
    if (hs_mutex == NULL) return ESP_ERR_NOT_SUPPORTED;
    if (xSemaphoreTake(hs_mutex, pdMS_TO_TICKS(50)) != pdTRUE) return ESP_ERR_TIMEOUT;

    esp_err_t ret = ESP_ERR_NOT_FOUND;
    for (int i = 0; i < handshakes.count; i++) {
        if (memcmp(handshakes.handshake[i].bssid, bssid, 6) == 0) {
            if (client_mac == NULL || memcmp(handshakes.handshake[i].mac_sta, client_mac, 6) == 0) {
                memcpy(out, &handshakes.handshake[i], sizeof(handshake_info_t));
                ret = ESP_OK;
                break;
            }
        }
    }

    xSemaphoreGive(hs_mutex);
    return ret;
}

int wifi_sniffer_get_handshake_status_for_target(const uint8_t *bssid) {
    if (!bssid) return 0;
    if (hs_mutex == NULL) return 0;
    if (xSemaphoreTake(hs_mutex, pdMS_TO_TICKS(50)) != pdTRUE) return 0;

    int status = 0;
    for (int i = 0; i < handshakes.count; i++) {
        if (memcmp(handshakes.handshake[i].bssid, bssid, 6) == 0) {
            if (handshakes.handshake[i].handshake_captured) status |= 1;
            if (handshakes.handshake[i].pmkid_captured) status |= 2;
        }
    }

    xSemaphoreGive(hs_mutex);
    return status;
}

esp_err_t wifi_sniffer_get_clients(client_list_t *out) {
    if (!out) return ESP_ERR_INVALID_ARG;
    if (cl_mutex == NULL) return ESP_ERR_NOT_SUPPORTED;
    if (xSemaphoreTake(cl_mutex, pdMS_TO_TICKS(50)) != pdTRUE) return ESP_ERR_TIMEOUT;

    *out = tracked_clients;

    xSemaphoreGive(cl_mutex);
    return ESP_OK;
}

uint8_t wifi_sniffer_get_clients_count(void) {
    if (cl_mutex == NULL) return 0;
    if (xSemaphoreTake(cl_mutex, pdMS_TO_TICKS(50)) != pdTRUE) return 0;

    uint8_t count = tracked_clients.count;

    xSemaphoreGive(cl_mutex);
    return count;
}
