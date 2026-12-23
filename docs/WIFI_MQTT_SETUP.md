# WiFi and MQTT Configuration

## Before uploading Gateway firmware, update WiFi credentials:

Edit file: `include/wifi_config.h`

```c
#define WIFI_SSID "YourActualWiFiName"     // Your WiFi SSID
#define WIFI_PASS "YourActualPassword"     // Your WiFi Password
```

## MQTT Broker

Use a dedicated TLS broker with a trusted CA. Never publish credentials or use deployment defaults. Local subscriber examples below are for a simulation broker only.

If you need to change it, edit:

```c
#define MQTT_BROKER_URI "mqtts://broker.example.invalid:8883"
```

## Testing MQTT

You can test the broker connection using mosquitto_sub:

```bash
# Subscribe to all telemetry
mosquitto_sub -h localhost -p 1883 -t "swiftlead/tel/#" -v

# Subscribe to specific nest
mosquitto_sub -h localhost -p 1883 -t "swiftlead/tel/02:00:00:00:00:01" -v
```

## Expected MQTT Topics

Gateway will publish to:

```
swiftlead/tel/02:00:00:00:00:01  (Nest MAC)
```

Payload format (JSON):

```json
{
  "esp32_uid": "02:00:00:00:00:01",
  "temp": 26.75,
  "rh": 44.65,
  "nh3": 0.19,
  "rssi": -52,
  "timestamp": 5772,
  "seq": 1
}
```
