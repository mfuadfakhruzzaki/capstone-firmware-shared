# Swiftlead Capstone Firmware — Gateway SDK

Paket ini berisi **source code Gateway** dan **header publik** untuk integrasi
dengan sistem Swiftlead ESP-NOW Multi-Node.

> **Jangan flash `firmware_bins/`.** Ini arsip historis dengan material kunci lama. Binary pengganti harus dibangun dan diprovisikan terpisah untuk seluruh peer; SDK ini tidak menyediakan source semua node.

## Alur gateway

```mermaid
flowchart LR
  N[Sensor] -->|ESP-NOW| G[ESP32 gateway]
  G -->|Telemetry| B[MQTT broker]
  B -->|Commands| G
  G -->|ESP-NOW| P[Pump and audio peers]
```

[Topik dan payload](docs/MQTT_TOPICS.md) · [Build terisolasi](docs/QUICKSTART.md) · [Batas distribusi](firmware_bins/README.md)

## 📁 Struktur

```
├── src/node_gateway/       # ✅ Full source code gateway
│   ├── main.c
│   ├── gateway_task.c
│   └── gateway_task.h
├── components/             # 📋 Header files only (API interface)
│   ├── common_core/        #    swiftlead_frames.h, controller.h
│   ├── common_net/         #    espnow_link.h, mqtt_manager.h, mqtt_topics.h
│   └── common_hal/         #    hal_adc_nh3.h, hal_gpio_relay.h, dll
├── include/
│   └── wifi_config.h.template  # Template konfigurasi WiFi/MQTT
├── docs/                   # Dokumentasi lengkap
├── firmware_bins/          # Pre-built firmware untuk node lain
├── platformio.ini          # Build configuration
└── CMakeLists.txt          # Build system
```

## Build tanpa perangkat

Gunakan Python 3.12, compiler C11 dan checkout sementara tanpa `.pio`. Di macOS/Linux:

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install platformio==6.2.0
python -I tests/build_config.py
pio run -e gateway
```

Hasil yang diharapkan: `gateway SUCCESS`. Tidak ada langkah upload. Jangan membagikan binary hasil build atau `wifi_config.h`.

## Pemeriksaan kontrak

```sh
cc -std=c11 -Wall -Wextra -Werror -Icomponents/common_net tests/mqtt.c -o /tmp/gw-test
/tmp/gw-test
```

Tes memeriksa format MAC, JSON, buffer yang terlalu kecil, dan jendela RH hingga 100%. Hasilnya satu JSON sintetis. Hanya environment **gateway** punya source aplikasi lengkap. `lib/*.a` adalah input build, bukan output `.pio/`.

Mode terhubung menonaktifkan kontrol RH lokal (`GW_LOCAL_PUMP_CONTROL=0`); periksa konfigurasi lama jika bermigrasi. Topik pompa dan audio dipakai bersama: gunakan satu lokasi per broker terisolasi. Lihat [kontrak](docs/MQTT_TOPICS.md). Jangan menganggap kunci bawaan lama atau binary distribusi aman; koordinasikan rotasi dan kompatibilitas dengan pemilik semua node.

## ⚠️ PENTING: Mencegah Error "Heap Memory" atau Crash
- **JANGAN MENGHAPUS** file `sdkconfig.*` di folder ini!
- Library precompiled (`libcommon_*.a`) dibangun menggunakan konfigurasi memory dan freeRTOS khusus dari file `sdkconfig` tersebut. Jika file ini dihapus, ESP-IDF akan membuat default `sdkconfig` baru yang *berbeda*, menyebabkan **memory corruption / heap error** saat runtime karena perbedaan alokasi struct di background.

## 📖 Dokumentasi

Lihat folder `docs/` untuk:
- **QUICKSTART.md** — Panduan cepat setup
- **MQTT_TOPICS.md** — Daftar MQTT topics dan payload
- **BACKEND_INTEGRATION.md** — Panduan integrasi backend
- **WIFI_MQTT_SETUP.md** — Setup WiFi & MQTT
- **spec.md** — Spesifikasi sistem lengkap

## ⚠️ Catatan

- Folder `components/` hanya berisi **header files** (interface definition).
  Implementasi disediakan sebagai pre-compiled library.
- Firmware node lain (nest, pump, lmb) tersedia sebagai binary di `firmware_bins/`.
- Jangan commit `wifi_config.h` ke version control!

## 📜 Lisensi

Kode ini bersifat **proprietary**. Tidak boleh didistribusikan ulang tanpa izin.
