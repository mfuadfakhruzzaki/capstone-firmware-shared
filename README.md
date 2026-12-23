# Swiftlead Capstone Firmware — Gateway SDK

Paket ini berisi **source code Gateway** dan **header publik** untuk integrasi
dengan sistem Swiftlead ESP-NOW Multi-Node.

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

## 🚀 Quick Start

1. Di checkout sementara yang bersih, jalankan `python3 -I tests/build_config.py` untuk membuat `include/wifi_config.h` sintetis. Skrip tidak menimpa konfigurasi yang ada.
2. Jangan flash hasil simulasi. Menyalin template mentah akan menghilangkan jalur radio saat optimasi karena kunci nol. Sebelum penggunaan nyata, provision Wi-Fi, URI MQTT TLS, CA, dan dua kunci ESP-NOW privat berbeda pada seluruh peer. Nilai nol menghentikan startup.
3. Build gateway: `pio run -e gateway`
4. Uji kontrak di host: `cc -std=c11 -Wall -Wextra -Werror -Icomponents/common_net tests/mqtt.c -o /tmp/gw-test && /tmp/gw-test`. Hasil berupa satu JSON telemetri sintetis, bukan komunikasi radio.

Gunakan PlatformIO Core 6.2.0 (misalnya `python3 -m venv .venv` lalu `.venv/bin/pip install platformio==6.2.0` dan aktifkan venv). Hanya environment **gateway** yang memiliki source lengkap. Output build `.pio/build/gateway/firmware.bin` bukan binary distribusi. Jangan flash untuk pengujian software.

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
