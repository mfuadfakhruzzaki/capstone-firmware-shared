#ifndef MQTT_MANAGER_H
#define MQTT_MANAGER_H

#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize WiFi and connect to AP
 *
 * @param ssid WiFi SSID
 * @param password WiFi password
 * @return esp_err_t ESP_OK on success
 */
esp_err_t mqtt_wifi_init(const char *ssid, const char *password);

/**
 * @brief Initialize MQTT client and connect to broker
 *
 * @param broker_uri MQTT broker URI (e.g., "mqtts://host:8883" for TLS)
 * @param ca_cert PEM-encoded CA certificate string, or NULL to skip
 * verification
 * @return esp_err_t ESP_OK on success
 */
esp_err_t mqtt_client_init(const char *broker_uri, const char *ca_cert);

/**
 * @brief Publish telemetry data to MQTT broker (with offline buffering)
 *
 * If MQTT is disconnected, data is stored in a circular buffer and
 * automatically flushed when the connection is restored.
 *
 * @param mac Source MAC address (6 bytes)
 * @param temp Temperature in Celsius
 * @param rh Relative humidity in %
 * @param nh3 NH3 concentration in ppm
 * @param rssi RSSI value
 * @param timestamp Unix timestamp in seconds (NTP synced)
 * @param seq Sequence number
 * @return esp_err_t ESP_OK on success, ESP_ERR_NO_MEM if buffer full
 */
esp_err_t mqtt_publish_telemetry(const uint8_t *mac, float temp, float rh,
                                 float nh3, int rssi, uint32_t timestamp,
                                 uint16_t seq);

/**
 * @brief Initialize SNTP (NTP client) for time synchronization
 *
 * @param timezone Timezone string (e.g., "WIB-7" for Jakarta)
 * @return esp_err_t ESP_OK on success
 */
esp_err_t mqtt_sntp_init(const char *timezone);

/**
 * @brief Get current Unix timestamp in seconds
 *
 * @return uint32_t Unix epoch timestamp (seconds since 1970-01-01)
 */
uint32_t mqtt_get_timestamp(void);

/**
 * @brief Check if time is synchronized with NTP
 *
 * @return true if time is synced, false otherwise
 */
bool mqtt_is_time_synced(void);

/**
 * @brief Check if MQTT client is connected
 *
 * @return true if connected, false otherwise
 */
bool mqtt_is_connected(void);

/**
 * @brief Check if WiFi is connected (has IP)
 *
 * @return true if connected, false otherwise
 */
bool mqtt_wifi_is_connected(void);

/**
 * @brief Get MQTT reconnect count since boot
 *
 * @return uint32_t Number of reconnections
 */
uint32_t mqtt_get_reconnect_count(void);

/**
 * @brief Get current WiFi channel
 *
 * @return uint8_t WiFi channel (0 if unknown)
 */
uint8_t mqtt_get_wifi_channel(void);

/**
 * @brief Get number of currently buffered (unflushed) telemetry entries
 *
 * @return int Number of buffered entries
 */
int mqtt_get_buffer_count(void);

/**
 * @brief Flush buffered telemetry data (called automatically on reconnect)
 *
 * @return int Number of entries flushed
 */
int mqtt_flush_buffer(void);

/**
 * @brief Callback function type for received MQTT commands
 *
 * @param topic MQTT topic string (e.g., "swiftlead/cmd/pump/set")
 * @param action Command action string (e.g., "sprayer_set")
 * @param value Command value (0 or 1)
 */
typedef void (*mqtt_cmd_callback_t)(const char *topic, const char *action,
                                    int value);

/**
 * @brief Set callback for MQTT command messages
 *
 * @param callback Callback function to handle commands
 * @return esp_err_t ESP_OK on success
 */
esp_err_t mqtt_set_command_callback(mqtt_cmd_callback_t callback);

#ifdef __cplusplus
}
#endif

#endif // MQTT_MANAGER_H
