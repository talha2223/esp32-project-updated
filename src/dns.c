#include "lwip/sockets.h"
#include "lwip/inet.h"
#include "esp_log.h"
#include "dns.h"
#include "mitm.h"

#define DNS_PORT 53
#define RESPONSE_IP_ADDR {192, 168, 4, 1}

static const char *TAG= "DNS_SERVER:";
static TaskHandle_t dns_server_task_handle = NULL;
static int dns_sock = -1;

static void dns_server_task(void *pvParameters) 
{
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_addr_len = sizeof(client_addr);
    char buf[512];
    int sock;

    if ((sock = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        ESP_LOGE(TAG, "Failed to create DNS socket");
        dns_server_task_handle = NULL;
        vTaskDelete(NULL);
        return;
    }
    dns_sock = sock;

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(DNS_PORT);

    if (bind(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        ESP_LOGE(TAG, "Failed to bind DNS socket");
        close(sock);
        dns_server_task_handle = NULL;
        vTaskDelete(NULL);
        return;
    }
    ESP_LOGD(TAG, "DNS server listening on port %d", DNS_PORT);

    uint8_t response_template[] = {
        0x00, 0x00, // ID
        0x81, 0x80, // Flag
        0x00, 0x01, // QDCOUNT
        0x00, 0x01, // ANCOUNT
        0x00, 0x00, // NSCOUNT
        0x00, 0x00, // ARCOUNT
    };
    const uint8_t ip_address[] = RESPONSE_IP_ADDR;
    const int response_template_len = sizeof(response_template);
    const int answer_len = 16;

    while (1) 
    {
        int len = recvfrom(sock, buf, sizeof(buf), 0, (struct sockaddr *)&client_addr, &client_addr_len);
        if (len < 0) {
            if (dns_sock < 0) break; // Socket closed
            ESP_LOGE(TAG, "Failed to receive DNS packet");
            continue;
        }
        if (len < 12) continue; // Too small for a valid DNS query

        // --- MITM LOGGING ---
        char client_ip[16];
        inet_ntoa_r(client_addr.sin_addr, client_ip, sizeof(client_ip));
        
        // Simple hostname extraction (labels to dots)
        // Handles DNS compression pointers per RFC 1035
        char hostname[64] = {0};
        uint8_t *p = (uint8_t *)&buf[12];
        uint8_t *msg_start = (uint8_t *)buf;
        int pos = 0;
        int jumps = 0;
        while (pos < (int)sizeof(hostname) - 1) {
            if (*p == 0) break;
            if ((*p & 0xC0) == 0xC0) {
                // Compression pointer: top 2 bits set, remaining 14 bits = offset
                if (jumps++ > 5) break; // Limit pointer indirection
                uint16_t offset = ((*p & 0x3F) << 8) | *(p + 1);
                if (offset >= len) break;
                p = msg_start + offset;
                continue;
            }
            int label_len = *p++;
            if (label_len == 0) break;
            if (label_len > 63) break;
            for (int i = 0; i < label_len && pos < (int)sizeof(hostname) - 1; i++) {
                hostname[pos++] = *p++;
            }
            if (*p != 0 && (*p & 0xC0) != 0xC0) hostname[pos++] = '.';
        }
        if (pos > 0) {
            mitm_log_dns(hostname, client_ip);
            ESP_LOGD(TAG, "DNS Query from %s: %s", client_ip, hostname);
        }

        // Response - check bounds to prevent overflow
        uint8_t response[512];
        int query_len = len - 12;
        if (query_len < 0) query_len = 0;
        int max_response = (int)sizeof(response) - response_template_len - answer_len;
        if (query_len > max_response) query_len = max_response;

        memcpy(response, response_template, response_template_len);
        response[0] = buf[0];
        response[1] = buf[1];
        
        int response_len = response_template_len;
        memcpy(&response[response_len], &buf[12], query_len);
        response_len += query_len;

        uint8_t answer[] = {
            0xC0, 0x0C, 0x00, 0x01, 0x00, 0x01, 
            0x00, 0x00, 0x00, 0x3C, 0x00, 0x04,
            ip_address[0], ip_address[1], ip_address[2], ip_address[3]
        };

        memcpy(&response[response_len], answer, sizeof(answer));
        response_len += sizeof(answer);
        sendto(sock, response, response_len, 0, (struct sockaddr *)&client_addr, client_addr_len);
    }
}

void dns_server_start(void)
{
    if (dns_server_task_handle != NULL) return;
    xTaskCreate(dns_server_task, "dns_server_task", 4096, NULL, 5, &dns_server_task_handle);
}

void dns_server_stop(void)
{
    if (dns_server_task_handle == NULL) return;
    if (dns_sock >= 0) {
        close(dns_sock);
        dns_sock = -1;
    }
    vTaskDelete(dns_server_task_handle);
    dns_server_task_handle = NULL;
}