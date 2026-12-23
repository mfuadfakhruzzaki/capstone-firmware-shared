#ifndef MQTT_TOPICS_H
#define MQTT_TOPICS_H

#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * MQTT Topic Structure for Swiftlead System
 * 
 * Gateway publishes telemetry data to backend MQTT broker
 * Backend uses esp32_uid to lookup node info from database
 */

// Topic prefixes
#define MQTT_PREFIX "swiftlead"

// Incoming commands are shared by every gateway on the same broker.
#define MQTT_TOPIC_PUMP MQTT_PREFIX "/cmd/pump/set"
#define MQTT_TOPIC_LMB MQTT_PREFIX "/cmd/lmb/set"

// Topic templates
#define MQTT_TOPIC_TELEMETRY    MQTT_PREFIX "/tel/%s"      // %s = esp32_uid (MAC)
#define MQTT_TOPIC_CONTROL      MQTT_PREFIX "/cmd/%s"      // %s = esp32_uid (MAC)
#define MQTT_TOPIC_ALERT        MQTT_PREFIX "/alert/%s"    // %s = rbw_id
#define MQTT_TOPIC_STATUS       MQTT_PREFIX "/status/%s"   // %s = esp32_uid (MAC)
#define MQTT_TOPIC_HEARTBEAT    MQTT_PREFIX "/heartbeat"   // Gateway heartbeat

/**
 * Helper macro to build telemetry topic
 * Usage: char topic[64]; MAKE_TELEMETRY_TOPIC(topic, mac_array);
 */
#define MAKE_TELEMETRY_TOPIC(buf, mac) \
    snprintf(buf, sizeof(buf), MQTT_PREFIX "/tel/%02X:%02X:%02X:%02X:%02X:%02X", \
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5])

/**
 * Helper macro to format MAC address string
 * Usage: char mac_str[18]; FORMAT_MAC(mac_str, mac_array);
 */
#define FORMAT_MAC(buf, mac) \
    snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X", \
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5])

/**
 * Helper function to build telemetry JSON payload
 * 
 * @param buf Output buffer
 * @param buf_size Buffer size
 * @param esp32_uid MAC address string (e.g., "24:6F:28:DD:EE:FF")
 * @param temp Temperature in Celsius
 * @param rh Relative humidity in %
 * @param nh3 NH3 concentration in ppm
 * @param rssi RSSI value
 * @param timestamp Unix timestamp in SECONDS (NTP synced, e.g., 1729929600)
 * @param seq Sequence number
 * @return Length of formatted string, or -1 on error
 */
static inline int mqtt_build_telemetry_json(
    char* buf, size_t buf_size,
    const char* esp32_uid,
    float temp, float rh, float nh3,
    int rssi, uint32_t timestamp, uint16_t seq)
{
    int n = snprintf(buf, buf_size,
        "{"
        "\"esp32_uid\":\"%s\","
        "\"temp\":%.2f,"
        "\"rh\":%.2f,"
        "\"nh3\":%.2f,"
        "\"rssi\":%d,"
        "\"timestamp\":%" PRIu32 ","
        "\"seq\":%u"
        "}",
        esp32_uid, temp, rh, nh3, rssi, timestamp, seq
    );
    return n < 0 || (size_t)n >= buf_size ? -1 : n;
}

/**
 * Helper function to build control command JSON payload
 * 
 * @param buf Output buffer
 * @param buf_size Buffer size
 * @param esp32_uid MAC address string
 * @param cmd Command name (e.g., "sprayer_set", "audio_set")
 * @param value Command value (0 or 1)
 * @param timestamp Unix timestamp in SECONDS (NTP synced)
 * @return Length of formatted string, or -1 on error
 */
static inline int mqtt_build_control_json(
    char* buf, size_t buf_size,
    const char* esp32_uid,
    const char* cmd,
    uint8_t value,
    uint32_t timestamp)
{
    int n = snprintf(buf, buf_size,
        "{"
        "\"esp32_uid\":\"%s\","
        "\"action\":\"%s\","
        "\"value\":%u,"
        "\"timestamp\":%" PRIu32
        "}",
        esp32_uid, cmd, value, timestamp
    );
    return n < 0 || (size_t)n >= buf_size ? -1 : n;
}

#ifdef __cplusplus
}
#endif

#endif // MQTT_TOPICS_H
