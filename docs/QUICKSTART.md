# Build terisolasi

Ikuti [README SDK](../README.md) dalam checkout sementara. Skrip `tests/build_config.py` menyalin template dengan kunci acak khusus kompilasi dan tujuan `.invalid`. File dibuat eksklusif; jika sudah ada, gunakan direktori lain. Template nol sengaja menolak startup sehingga compiler dapat menghapus bagian radio. Jangan flash artefak uji.

| Gejala | Pemeriksaan |
|---|---|
| `wifi_config.h` tidak ditemukan | Jalankan generator di checkout sementara sebelum `pio run -e gateway`. |
| Link gagal atau binary sangat kecil | Cocokkan Espressif32 6.12.0, ESP-IDF 5.5.0, tiga `.a` dan `sdkconfig.gateway`. Pastikan kunci sintetis dihasilkan. |
| Perintah pompa tidak diproses | Mode mandiri dan kontrol MQTT sengaja eksklusif. Periksa `GW_LOCAL_PUMP_CONTROL` dan [kontrak](MQTT_TOPICS.md). |
| Tidak ada pembacaan | Cocokkan MAC, channel dan format frame. Kompilasi bukan bukti koneksi radio. |

Jangan memakai alamat peer contoh, kunci lama, atau binary arsip untuk instalasi fisik. Library tertutup dan node lain memerlukan pemilik source. Konfigurasi MQTT TLS perangkat terpisah dari broker simulasi lokal.
