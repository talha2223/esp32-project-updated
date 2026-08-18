#include <string.h>
#include <time.h>
#include "esp_log.h"
#include <esp_timer.h>
#include "mitm.h"
#include <cJSON.h>



static mitm_client_t clients[MAX_MITM_CLIENTS];
static mitm_log_t traffic_logs[MAX_MITM_LOGS];
static mitm_config_t mitm_cfg = { .force_redirect = true, .dns_mode = 0 };
static uint16_t log_ptr = 0;
static uint16_t total_logs = 0;

void mitm_init(void) {
    memset(clients, 0, sizeof(clients));
    memset(traffic_logs, 0, sizeof(traffic_logs));
    log_ptr = 0;
    total_logs = 0;
}

mitm_config_t* mitm_get_config(void) { return &mitm_cfg; }
void mitm_set_config(mitm_config_t *cfg) { if(cfg) mitm_cfg = *cfg; }

static int get_client_index(const char *ip) {
    for (int i = 0; i < MAX_MITM_CLIENTS; i++) {
        if (clients[i].active && strcmp(clients[i].ip, ip) == 0) {
            return i;
        }
    }
    // New client
    for (int i = 0; i < MAX_MITM_CLIENTS; i++) {
        if (!clients[i].active) {
            clients[i].active = true;
            strlcpy(clients[i].ip, ip, sizeof(clients[i].ip));
            clients[i].last_seen = esp_timer_get_time() / 1000000;
            return i;
        }
    }
    return -1; // No space
}

void mitm_log_dns(const char *hostname, const char *client_ip) {
    int idx = get_client_index(client_ip);
    if (idx >= 0) {
        strlcpy(clients[idx].hostname, hostname, sizeof(clients[idx].hostname));
        clients[idx].last_seen = esp_timer_get_time() / 1000000;
    }
}

void mitm_log_http(const char *method, const char *host, const char *path, const char *payload, const char *client_ip) {
    int idx = get_client_index(client_ip);
    
    mitm_log_t *log = &traffic_logs[log_ptr];
    log->client_idx = (idx >= 0) ? idx : 255;
    strlcpy(log->method, method, sizeof(log->method));
    strlcpy(log->host, host ? host : "Unknown", sizeof(log->host));
    strlcpy(log->path, path, sizeof(log->path));
    if (payload) {
        strlcpy(log->payload, payload, sizeof(log->payload));
    } else {
        log->payload[0] = '\0';
    }
    log->timestamp = esp_timer_get_time() / 1000000;

    log_ptr = (log_ptr + 1) % MAX_MITM_LOGS;
    if (total_logs < MAX_MITM_LOGS) total_logs++;
}

void mitm_clear_logs(void) {
    log_ptr = 0;
    total_logs = 0;
}

int mitm_get_client_count(void) {
    int count = 0;
    for (int i = 0; i < MAX_MITM_CLIENTS; i++) {
        if (clients[i].active) count++;
    }
    return count;
}

bool mitm_get_client(int index, mitm_client_t *out) {
    if (!out) return false;
    int count = 0;
    for (int i = 0; i < MAX_MITM_CLIENTS; i++) {
        if (clients[i].active) {
            if (count == index) {
                memcpy(out, &clients[i], sizeof(mitm_client_t));
                return true;
            }
            count++;
        }
    }
    return false;
}

int mitm_get_clients_json(char *buf, int len) {
    cJSON *root = cJSON_CreateArray();
    for (int i = 0; i < MAX_MITM_CLIENTS; i++) {
        if (clients[i].active) {
            cJSON *c = cJSON_CreateObject();
            cJSON_AddStringToObject(c, "ip", clients[i].ip);
            cJSON_AddStringToObject(c, "host", clients[i].hostname);
            cJSON_AddNumberToObject(c, "seen", clients[i].last_seen);
            cJSON_AddItemToArray(root, c);
        }
    }
    char *j = cJSON_PrintUnformatted(root);
    int res = snprintf(buf, len, "%s", j);
    free(j);
    cJSON_Delete(root);
    return res;
}

int mitm_get_logs_json(char *buf, int len) {
    cJSON *root = cJSON_CreateArray();
    int start = (total_logs < MAX_MITM_LOGS) ? 0 : log_ptr;
    for (int i = 0; i < total_logs; i++) {
        int idx = (start + i) % MAX_MITM_LOGS;
        cJSON *log_obj = cJSON_CreateObject();
        cJSON_AddNumberToObject(log_obj, "cid", traffic_logs[idx].client_idx);
        cJSON_AddStringToObject(log_obj, "m", traffic_logs[idx].method);
        cJSON_AddStringToObject(log_obj, "h", traffic_logs[idx].host);
        cJSON_AddStringToObject(log_obj, "p", traffic_logs[idx].path);
        cJSON_AddStringToObject(log_obj, "d", traffic_logs[idx].payload); 
        cJSON_AddNumberToObject(log_obj, "t", traffic_logs[idx].timestamp);
        cJSON_AddItemToArray(root, log_obj);
    }
    char *j = cJSON_PrintUnformatted(root);
    int res = snprintf(buf, len, "%s", j);
    free(j);
    cJSON_Delete(root);
    return res;
}
