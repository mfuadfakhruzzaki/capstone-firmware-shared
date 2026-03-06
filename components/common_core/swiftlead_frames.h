#ifndef SWIFTLEAD_FRAMES_H
#define SWIFTLEAD_FRAMES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Protocol version
#define SL_VER 0x01

// Message types
#define SL_MSG_TEL_NEST 0x10 // Telemetry from Nest
#define SL_MSG_CTRL 0x20     // Control message
#define SL_MSG_PING 0x30     // Ping for channel discovery & heartbeat

// Control commands
#define SL_CMD_SPRAYER_SET 0x01 // Sprayer ON/OFF command
#define SL_CMD_AUDIO_SET 0x02   // Audio ON/OFF command
#define SL_CMD_CALL_BIRD 0x03   // Bird call audio command

// Ping Frame (Any Node → Gateway) — for channel discovery & heartbeat
typedef struct {
  uint8_t ver;
  uint8_t type; // SL_MSG_PING
  uint32_t node_id;
  uint16_t crc16;
} __attribute__((packed)) sl_ping_t;

// Telemetry Frame (Nest → Gateway)
typedef struct {
  uint8_t ver;
  uint8_t type;
  uint16_t sequence_number;
  uint32_t timestamp_ms;
  uint32_t node_id;   // Unique node identifier (matches backend)
  uint32_t sensor_id; // Sensor identifier (optional, for multi-sensor nodes)
  float temperature_celsius;
  float relative_humidity;
  float nh3_concentration_ppm;
  int8_t rssi_hint;
  uint16_t crc16;
} __attribute__((packed)) sl_tel_nest_t;

// Control Frame (Gateway → Pump/LMB)
typedef struct {
  uint8_t ver;
  uint8_t type;
  uint16_t sequence_number;
  uint32_t timestamp_ms;
  uint32_t target_node_id; // Target node for control command
  uint8_t command;
  uint8_t value;
  uint16_t crc16;
} __attribute__((packed)) sl_ctrl_t;

// CRC16 calculation function
uint16_t sl_crc16(const void *data, size_t len);

#ifdef __cplusplus
}
#endif

#endif // SWIFTLEAD_FRAMES_H
