#ifndef _VENDORS_H
#define _VENDORS_H

typedef enum {
    GENERIC = 0x00,
    VODAFONE,
    FASTWEB,
    TPLINK,
    TIM,
    DLINK,
    SKYWIFI,
    WIND,
    LINKEM,
    HUAWEI,
    NETGER,
    TISCALI,
    FRITZBOX,
    NETIS,
    ASUS,
    LINKSYS,
    BELKIN,
    APPLE,
    GOOGLE,
    UBIQUITI,
    TENDATECH,
    XIAOMI,
    ZTE,
    ACTIONTEC,
    ARRIS,
    TECHNICOLOR,
    SAGEMCOM
} vendors_t;


typedef struct {
    uint8_t oui[3];
    vendors_t vendor;
} oui_entry_t;


typedef struct {
    const char *uri;
    const char *logo;
    size_t logo_size;
} logo_entry_t;


/**
 * @brief Get vendor from ssid and/or bssid
 * 
 * @param ssid 
 * @param bssid (optional, can be NULL)
 * @return vendors_t 
 */
vendors_t getVendor(char *ssid, uint8_t *bssid);


/**
 * @brief Return the vendor string
 * 
 * @param vendor 
 * @return const char* 
 */
const char * vendorToString(vendors_t vendor);


#endif
