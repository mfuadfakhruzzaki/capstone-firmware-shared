# MQTT Topic Design - Swiftlead System

## Overview

Gateway adalah satu-satunya node yang berkomunikasi dengan MQTT broker.
Semua node lain (Nest, Pump, LMB) menggunakan ESP-NOW untuk komunikasi lokal.

## Topic Structure

### 1. Telemetry (Nest → Gateway → MQTT)

```
Topic: swiftlead/tel/{MAC_ADDRESS}
Example: swiftlead/tel/24:6F:28:DD:EE:FF

Payload:
{
  "esp32_uid": "24:6F:28:DD:EE:FF",
  "temp": 28.5,
  "rh": 75.2,
  "nh3": 0.15,
  "rssi": -45,
  "timestamp": 1234567890,
  "seq": 123
}
```

### Control Commands (backend → gateway)

`swiftlead/cmd/pump/set` → `{"action":"sprayer_set","value":1}` (0 off, 1 on).
`swiftlead/cmd/lmb/set` → `audio_set_lmb`, `audio_set_nest` or `call_bird` in `action`.
Shared topics are **not** per-MAC: isolate one site per broker. Publish is not proof of actuation.
Telemetry uses °C, % RH, ppm NH3, RSSI (dBm), Unix seconds and sequence number.


### 3. Alerts (Gateway → MQTT)

```
Topic: swiftlead/alert/{RBW_ID}
Example: swiftlead/alert/550e8400-e29b-41d4-a716-446655440000
```

### 4. Gateway Health (Gateway → MQTT)

```
Topic: swiftlead/heartbeat
Payload: Gateway status, uptime, connected nodes, etc.
```

## Why MAC Address as Topic Key?

✅ **Unique**: Every ESP32 has factory-burned unique MAC
✅ **No Configuration**: Automatically available, no manual assignment
✅ **Database Lookup**: `esp32_uid` column in database maps to full node info
✅ **Scalable**: Easy to add new nodes without topic conflicts
✅ **Traceable**: Hardware-level identifier for debugging

## Data Flow

```
┌─────────┐
│  Nest   │ MAC: 24:6F:28:DD:EE:FF
│ (ESP32) │ Telemetry via ESP-NOW
└────┬────┘
     │
     ↓
┌─────────────┐
│   Gateway   │ Receives ESP-NOW from source MAC
│   (ESP32)   │ Publishes to MQTT
└─────┬───────┘
      │
      ↓ MQTT Publish
Topic: swiftlead/tel/24:6F:28:DD:EE:FF
Payload: {"esp32_uid":"24:6F:28:DD:EE:FF", "temp":28.5, ...}
      │
      ↓
┌─────────────┐
│    MQTT     │ Broker (Mosquitto, HiveMQ, etc.)
│   Broker    │
└─────┬───────┘
      │
      ↓ Subscribe: swiftlead/tel/#
┌─────────────┐
│   Backend   │ Query DB: SELECT * FROM node WHERE esp32_uid='24:6F:28:...'
│  (Node.js)  │ Get: rbw_id, node_code, sensor_ids
└─────┬───────┘
      │
      ↓ INSERT sensor_reading
┌─────────────┐
│ PostgreSQL  │ Store: sensor_id, value, timestamp
│  Database   │
└─────────────┘
```

## Provisioning Workflow

### 1. Flash ESP32 Node

```bash
# Upload firmware
platformio run -e nest -t upload --upload-port COM4

# Serial monitor akan print:
# ====================================
# ESP32 MAC: 24:6F:28:DD:EE:FF
# ====================================
```

### 2. Copy MAC Address dari Serial Log

Tinggal copy-paste MAC yang muncul di serial monitor

### 3. Register di Database (via Web Dashboard atau SQL)

```sql
INSERT INTO node (id, rbw_id, node_type, node_code, esp32_uid)
VALUES (
  gen_random_uuid(),
  'rbw-uuid-cikarang',
  'nest',
  'NEST-LT1-01',
  '24:6F:28:DD:EE:FF'  -- Paste MAC dari serial log
);
```

### 4. Done!

Node mulai kirim data → Gateway publish ke MQTT → Backend lookup dan store

## Subscribe Patterns

```bash
# All telemetry
mosquitto_sub -t "swiftlead/tel/#"

# Specific node
mosquitto_sub -t "swiftlead/tel/24:6F:28:DD:EE:FF"

# All commands
mosquitto_sub -t "swiftlead/cmd/#"

# All alerts
mosquitto_sub -t "swiftlead/alert/#"

# Everything
mosquitto_sub -t "swiftlead/#"
```

## Benefits

1. **Simple**: No complex topic hierarchy, just prefix + MAC
2. **Automatic**: MAC address available tanpa konfigurasi manual
3. **Database-Driven**: Metadata lengkap (RBW, floor, location) di database
4. **Flexible**: Mudah tambah/hapus node tanpa ubah topic structure
5. **Efficient**: Gateway aggregasi data sebelum publish (hemat bandwidth)

## Files Modified

- ✅ `src/node_nest/main.c` - Print MAC, derive node_id from MAC
- ✅ `src/node_pump/main.c` - Print MAC at startup
- ✅ `src/node_lmb/main.c` - Print MAC at startup
- ✅ `src/node_gateway/gateway_task.c` - Capture source MAC, log for MQTT
- ✅ `components/common_net/mqtt_topics.h` - Helper macros and functions
- ✅ `BACKEND_INTEGRATION.md` - Complete backend integration guide

## Next Steps

Gateway akan butuh MQTT client library. Implementasi MQTT publish akan ditambahkan dengan:

- ESP-IDF built-in `esp_mqtt_client`
- Connection ke MQTT broker (WiFi + MQTT)
- Publish telemetry dengan format JSON
- QoS 1 untuk guaranteed delivery

Lihat `BACKEND_INTEGRATION.md` untuk detail backend implementation.
