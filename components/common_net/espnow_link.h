#ifndef ESPNOW_LINK_H
#define ESPNOW_LINK_H

#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief ESP-NOW RX callback function type
 *
 * @param mac Source MAC address
 * @param data Received data
 * @param len Data length
 * @param rssi RSSI value
 */
typedef void (*espnow_rx_cb)(const uint8_t *mac, const uint8_t *data, int len,
                             int rssi);

/**
 * @brief Initialize ESP-NOW
 *
 * @param channel WiFi channel (1-14)
 * @param pmk16 16-byte PMK (Primary Master Key), use all zeros to disable
 * encryption
 * @return esp_err_t ESP_OK on success
 */
esp_err_t espnow_init(uint8_t channel, const uint8_t *pmk16);

/**
 * @brief Add a peer to ESP-NOW
 *
 * @param mac Peer MAC address (6 bytes)
 * @param lmk16 16-byte LMK (Local Master Key), use all zeros to disable
 * encryption
 * @return esp_err_t ESP_OK on success
 */
esp_err_t espnow_add_peer(const uint8_t *mac, const uint8_t *lmk16);

/**
 * @brief Send data via ESP-NOW with delivery tracking
 *
 * @param mac Destination MAC address (6 bytes)
 * @param data Data to send
 * @param len Data length
 * @param retry Number of retry attempts (0 = no retry)
 * @return esp_err_t ESP_OK on success
 */
esp_err_t espnow_send(const uint8_t *mac, const void *data, int len, int retry);

/**
 * @brief Set RX callback function
 *
 * @param cb Callback function
 * @return esp_err_t ESP_OK on success
 */
esp_err_t espnow_set_rx_cb(espnow_rx_cb cb);

/**
 * @brief Get count of consecutive send failures (no MAC-level ACK)
 *
 * @return uint32_t Number of consecutive failed sends
 */
uint32_t espnow_get_send_fail_count(void);

/**
 * @brief Reset the consecutive send failure counter
 */
void espnow_reset_send_fail_count(void);

/**
 * @brief Change ESP-NOW operating channel at runtime
 * Only works when WiFi is NOT connected (sensor nodes only).
 *
 * @param channel New WiFi channel (1-14)
 * @return esp_err_t ESP_OK on success
 */
esp_err_t espnow_set_channel(uint8_t channel);

/**
 * @brief Get the current WiFi channel
 *
 * @return uint8_t Current channel (0 if unknown)
 */
uint8_t espnow_get_channel(void);

/**
 * @brief Discover Gateway channel by scanning all WiFi channels.
 *
 * Sends a test packet on each channel (starting with hint_channel)
 * and waits for MAC-level ACK. Only works when WiFi is NOT connected
 * to an AP (sensor nodes only).
 *
 * @param peer_mac Gateway MAC address (6 bytes)
 * @param ping_data Data to send as test (e.g., sl_ping_t)
 * @param ping_len Length of test data
 * @param hint_channel Channel to try first (from ESPNOW_CHANNEL)
 * @return uint8_t Found channel (1-14), or 0 if not found
 */
uint8_t espnow_discover_channel(const uint8_t *peer_mac, const void *ping_data,
                                int ping_len, uint8_t hint_channel);

#ifdef __cplusplus
}
#endif

#endif // ESPNOW_LINK_H
