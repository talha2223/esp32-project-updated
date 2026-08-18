#ifndef _MITM_H_
#define _MITM_H_

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

#define MAX_MITM_CLIENTS 16
#define MAX_MITM_LOGS 64

typedef struct {
    uint8_t mac[6];
    char ip[16];
    char hostname[64];
    uint32_t last_seen;
    bool active;
} mitm_client_t;

typedef struct {
    uint8_t client_idx;
    char method[8];
    char host[64];
    char path[128];
    char payload[64]; // Captured credentials or form-data
    uint32_t timestamp;
} mitm_log_t;

typedef struct {
    bool force_redirect;
    uint8_t dns_mode; // 0: All, 1: Selective
} mitm_config_t;

void mitm_init(void);
mitm_config_t* mitm_get_config(void);
void mitm_set_config(mitm_config_t *cfg);
void mitm_log_dns(const char *hostname, const char *client_ip);
void mitm_log_http(const char *method, const char *host, const char *path, const char *payload, const char *client_ip);
void mitm_clear_logs(void);

// Data retrieval for API
int mitm_get_clients_json(char *buf, int len);
int mitm_get_logs_json(char *buf, int len);

// Raw client access for standalone UI
int mitm_get_client_count(void);
bool mitm_get_client(int index, mitm_client_t *out);

#endif /* _MITM_H_ */
