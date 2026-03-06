# Swiftlead Quick Reference - Windows PowerShell

## Build Commands

### Using Helper Script (Recommended)

```powershell
# Build
.\build.ps1 -Node gateway -Action build
.\build.ps1 -Node nest -Action build
.\build.ps1 -Node pump -Action build
.\build.ps1 -Node lmb -Action build

# Upload
.\build.ps1 -Node gateway -Action upload -Port COM4
.\build.ps1 -Node nest -Action upload -Port COM5

# Monitor
.\build.ps1 -Node gateway -Action monitor -Port COM4
```

### Using PlatformIO Core Directly

```powershell
$PIO = "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe"

# Build
& $PIO run -e gateway
& $PIO run -e nest

# Upload
& $PIO run -e gateway -t upload --upload-port COM4
& $PIO run -e nest -t upload --upload-port COM5

# Monitor
& $PIO device monitor -p COM4 -b 115200

# Clean
& $PIO run -e gateway -t clean
```

## First Time Setup Checklist

1. ✅ Project structure created
2. ⬜ Build gateway node
3. ⬜ Upload gateway and note MAC address from serial monitor
4. ⬜ Update `GW_MAC` in `src/node_nest/main.c`
5. ⬜ Build and upload nest node
6. ⬜ Build and upload pump node
7. ⬜ Note pump MAC address from serial monitor
8. ⬜ Update `PUMP_MAC` in `src/node_gateway/gateway_task.c`
9. ⬜ Re-upload gateway node
10. ⬜ Test system: Nest → Gateway → Pump

## Common COM Port Commands

```powershell
# List available COM ports
Get-WmiObject Win32_SerialPort | Select-Object DeviceID, Description

# Or using mode command
mode

# Find Arduino/ESP32 devices
Get-PnpDevice -Class Ports | Where-Object {$_.FriendlyName -like "*USB*"}
```

## MAC Address Configuration

### Gateway MAC (update in nest node)

File: `src/node_nest/main.c`

```c
static const uint8_t GW_MAC[6] = { 0x4C, 0xC3, 0x82, 0xC4, 0xD2, 0x18 };
```

### Pump MAC (update in gateway node)

File: `src/node_gateway/gateway_task.c`

```c
static const uint8_t PUMP_MAC[6] = { 0x24, 0x6F, 0x28, 0xDD, 0xEE, 0xFF };
```

## Hardware Pin Configuration

### Nest Node

- SHT31 SDA: GPIO21
- SHT31 SCL: GPIO22
- NH3 Sensor: GPIO34 (ADC)

### Pump Node

- Relay: GPIO2 (configurable in `src/node_pump/main.c`)

## Troubleshooting

### "The term 'pio' is not recognized"

Use the full path or helper script:

```powershell
~\.platformio\penv\Scripts\platformio.exe
# OR
.\build.ps1
```

### Build the wrong node

```powershell
# Clean and rebuild
.\build.ps1 -Node gateway -Action clean
.\build.ps1 -Node gateway -Action build
```

### Can't find ESP32 port

1. Install CH340/CP2102 USB driver
2. Check Device Manager → Ports (COM & LPT)
3. Try different USB cable
4. Press ESP32 BOOT button while uploading

## Project Files

```
📁 capstone/
├── 📄 build.ps1              # Build helper script
├── 📄 platformio.ini         # Build configuration
├── 📁 components/            # Shared libraries
│   ├── common_core/          # Protocol & control
│   ├── common_net/           # ESP-NOW
│   └── common_hal/           # Hardware drivers
└── 📁 src/
    ├── node_gateway/         # ⚙️ Gateway
    ├── node_nest/            # 🌡️ Nest (sensors)
    ├── node_pump/            # 💧 Pump (relay)
    └── node_lmb/             # 🔊 LMB (audio)
```

## Support

See full documentation in `spec.md`
