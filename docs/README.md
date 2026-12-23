> Referensi desain historis, bukan instruksi build SDK. Hanya source gateway yang tersedia; ikuti [README SDK](../README.md) dan [kontrak aktual](MQTT_TOPICS.md). Kontrol lokal opsional, PMK/LMK privat wajib.

# Swiftlead - Smart Poultry Farm Monitoring System

ESP32-based IoT system for monitoring and controlling chicken coop environment using ESP-NOW wireless protocol.

## Quick Start

### 1. Build & Upload (Windows PowerShell)

Use the provided PowerShell script for easy building:

```powershell
# Build only
.\build.ps1 -Node gateway -Action build
.\build.ps1 -Node nest -Action build

# Build and upload
.\build.ps1 -Node gateway -Action upload
.\build.ps1 -Node nest -Action upload

# Upload to specific port
.\build.ps1 -Node gateway -Action upload -Port COM4

# Monitor serial output
.\build.ps1 -Node gateway -Action monitor
.\build.ps1 -Node gateway -Action monitor -Port COM4

# Clean build
.\build.ps1 -Node gateway -Action clean
```

**Alternative - Direct PlatformIO commands:**

```powershell
# Using PlatformIO Core directly
~\.platformio\penv\Scripts\platformio.exe run -e gateway -t upload
~\.platformio\penv\Scripts\platformio.exe device monitor -b 115200

# Or use PlatformIO IDE buttons in VS Code status bar
```

### 2. Configure MAC Addresses

⚠️ **IMPORTANT**: You must update the MAC addresses in the code!

1. **Flash Gateway** and check serial monitor for its MAC address:

   ```
   I (xxx) wifi:mode : sta (4c:c3:82:c4:d2:18)
   ```

2. **Update Nest node** with Gateway MAC:

   - Edit `src/node_nest/main.c`
   - Update the `GW_MAC` array with the Gateway's MAC

3. **Flash Pump** and check serial monitor for its MAC address

4. **Update Gateway** with Pump MAC:

   - Edit `src/node_gateway/gateway_task.c`
   - Update the `PUMP_MAC` array with the Pump's MAC

5. **Rebuild and reflash** Nest and Gateway nodes

### 3. Hardware Connections

#### Nest Node (Sensor)

```
ESP32           SHT31
GPIO21 (SDA) ─→ SDA
GPIO22 (SCL) ─→ SCL
3.3V         ─→ VCC
GND          ─→ GND

ESP32           NH3 Sensor
GPIO34       ─→ AOUT
3.3V/5V      ─→ VCC
GND          ─→ GND
```

#### Pump Node (Relay)

```
ESP32           Relay Module
GPIO2        ─→ IN
3.3V         ─→ VCC
GND          ─→ GND
```

## Project Structure

```
capstone/
├── components/
│   ├── common_core/       # Protocol & control logic
│   │   ├── swiftlead_frames.h/c
│   │   └── controller.h/c
│   ├── common_net/        # ESP-NOW communication
│   │   └── espnow_link.h/c
│   └── common_hal/        # Hardware drivers
│       ├── hal_i2c_sht31.h/c
│       ├── hal_adc_nh3.h/c
│       └── hal_gpio_relay.h/c
└── src/
    ├── node_gateway/      # Gateway (decision maker)
    ├── node_nest/         # Nest (sensors)
    ├── node_pump/         # Pump (relay control)
    └── node_lmb/          # LMB (audio control)
```

## System Architecture

### Data Flow

```
Nest (Sensors) ─[ESP-NOW]→ Gateway ─[ESP-NOW]→ Pump (Relay)
                              ↓
                         Control Logic
                     (Hysteresis 80-90% RH)
```

### Control Algorithm

- If RH < 80% → Pump ON (spray to increase humidity)
- If RH > 90% → Pump OFF (stop spraying)
- Between 80-90% → Maintain current state (hysteresis)

## Troubleshooting

### Build Issues

If you get build errors or wrong node is being compiled:

```powershell
# Full clean and rebuild
pio run -e gateway -t fullclean
pio run -e gateway

# Or manually delete build folder
Remove-Item -Recurse -Force .pio\build\gateway
pio run -e gateway
```

### ESP-NOW Communication Issues

1. **Check MAC addresses** are correctly configured
2. **Verify WiFi channel** is set to 6 on all nodes
3. **Check serial logs** for send/receive confirmations
4. **Test range** - ESP-NOW works best within ~100m line-of-sight

### Sensor Issues

**SHT31 not reading:**

- Check I2C wiring (SDA=GPIO21, SCL=GPIO22)
- Verify sensor address (0x44)
- Check pull-up resistors on I2C lines

**NH3 sensor always 0:**

- Verify ADC pin (GPIO34)
- Check sensor power supply
- Allow sensor warm-up time (~24-48 hours for accurate readings)

## Configuration

### Change Node Identification

Edit in `src/node_nest/main.c`:

```c
m.site = 1;   // Site/location ID
m.floor = 1;  // Floor number
m.index = 1;  // Nest index within floor
```

### Change Relay GPIO

Edit in `src/node_pump/main.c`:

```c
#define RELAY_GPIO GPIO_NUM_2  // Change to your GPIO
```

### Change Control Thresholds

Edit in `components/common_core/controller.c`:

```c
static const float RH_THRESHOLD_LOW  = 80.0f;
static const float RH_THRESHOLD_HIGH = 90.0f;
```

## Monitoring

### Gateway Logs

```
I (xxx) GW: TEL site=1 fl=1 idx=1 seq=123 T=28.50 RH=75.20 NH3=12.30 rssi=-45
I (xxx) GW: CTRL SPRAYER -> ON (RH_global=75.20)
```

### Nest Logs

```
I (xxx) NEST: SENT seq=123 T=28.50 RH=75.20 NH3=12.30
```

### Pump Logs

```
I (xxx) PUMP: CTRL received: SPRAYER -> ON
```

## License

See spec.md for full project documentation.
