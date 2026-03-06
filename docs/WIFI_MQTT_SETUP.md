# WiFi and MQTT Configuration

## Before uploading Gateway firmware, update WiFi credentials:

Edit file: `include/wifi_config.h`

```c
#define WIFI_SSID "YourActualWiFiName"     // Your WiFi SSID
#define WIFI_PASS "YourActualPassword"     // Your WiFi Password
```

## MQTT Broker

Current broker: `mqtt://13.229.95.58:1883`

If you need to change it, edit:

```c
#define MQTT_BROKER_URI "mqtt://your-broker-ip:1883"
```

## Testing MQTT

You can test the broker connection using mosquitto_sub:

```bash
# Subscribe to all telemetry
mosquitto_sub -h 13.229.95.58 -p 1883 -t "swiftlead/tel/#" -v

# Subscribe to specific nest
mosquitto_sub -h 13.229.95.58 -p 1883 -t "swiftlead/tel/4C:C3:82:BF:09:E8" -v
```

## Expected MQTT Topics

Gateway will publish to:

```
swiftlead/tel/4C:C3:82:BF:09:E8  (Nest MAC)
```

Payload format (JSON):

```json
{
  "esp32_uid": "4C:C3:82:BF:09:E8",
  "temp": 26.75,
  "rh": 44.65,
  "nh3": 0.19,
  "rssi": -52,
  "timestamp": 5772,
  "seq": 1
}
```
