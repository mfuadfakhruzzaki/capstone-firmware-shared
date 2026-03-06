# Swiftlead Quick Start Guide

## 🚀 Setup Pertama

1. Install [PlatformIO](https://platformio.org/install) (VS Code extension atau CLI)
2. Copy `include/wifi_config.h.template` → `include/wifi_config.h`
3. Isi kredensial WiFi, MQTT broker, dan CA cert di `wifi_config.h`

## ⚡ Flash Semua Node (Cara Cepat)

Gunakan script `flash.ps1` — tinggal pilih node dan port:

```powershell
# Lihat port yang tersedia
.\flash.ps1 list

# Flash gateway (BUILD dari source + flash)
.\flash.ps1 gateway COM4

# Flash node lain (langsung dari binary, tanpa build)
.\flash.ps1 nest COM5
.\flash.ps1 pump COM6
.\flash.ps1 lmb COM7

# Flash + buka serial monitor
.\flash.ps1 gateway COM4 -mon
```

> **Note:** Hanya **gateway** yang di-build dari source code.
> Node lain (nest, pump, lmb) langsung di-flash dari binary di `firmware_bins/`.

## 🔧 Yang Perlu Kamu Edit

Kamu hanya perlu fokus di **gateway**:

```
src/node_gateway/
├── main.c           # Entry point gateway
├── gateway_task.c   # Logic utama gateway
└── gateway_task.h   # Header
```

## 📡 Setup MAC Address

Setelah flash, catat MAC address dari serial monitor masing-masing ESP32:

1. Flash gateway → catat MAC-nya
2. Update `GW_MAC` di firmware nest (sudah di-hardcode di binary,
   kalau perlu ganti kontak pemilik firmware)
3. Flash pump → catat MAC-nya
4. Update `PUMP_MAC` di `src/node_gateway/gateway_task.c`:
   ```c
   static const uint8_t PUMP_MAC[6] = { 0x24, 0x6F, 0x28, 0xDD, 0xEE, 0xFF };
   ```
5. Re-flash gateway: `.\flash.ps1 gateway COM4`

## 🛠️ Manual PlatformIO Commands

Kalau mau pakai PlatformIO langsung:

```powershell
# Build gateway
pio run -e gateway

# Upload gateway
pio run -e gateway -t upload --upload-port COM4

# Serial monitor
pio device monitor -p COM4 -b 115200

# Clean build
pio run -e gateway -t clean
```

## 🔍 Troubleshooting

| Problem | Solusi |
|---------|--------|
| Port tidak terdeteksi | Install driver CH340/CP2102, coba kabel lain |
| Upload gagal | Tekan tombol BOOT di ESP32 saat upload |
| `pio` not found | Pakai full path: `~\.platformio\penv\Scripts\platformio.exe` |
| Binary flash gagal | Pastikan `esptool` terinstall: `pip install esptool` |

## 📁 Struktur Project

```
├── src/node_gateway/      ← ✏️ EDIT DI SINI
├── components/            ← Header files (jangan diubah)
├── firmware_bins/         ← Binary node lain (tinggal flash)
│   ├── nest.bin
│   ├── pump.bin
│   ├── lmb.bin
│   └── gateway.bin        ← Backup binary gateway
├── flash.ps1              ← ⚡ Script flash helper
└── platformio.ini         ← Build config
```
