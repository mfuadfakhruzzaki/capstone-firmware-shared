> Referensi desain historis, bukan instruksi build SDK. Hanya source gateway yang tersedia; ikuti [README SDK](../README.md) dan [kontrak aktual](MQTT_TOPICS.md). Kontrol lokal opsional, PMK/LMK privat wajib.

# Swiftlead - Sistem Monitoring dan Kontrol Kandang Ayam

## Ringkasan Proyek

Sistem IoT berbasis ESP32 untuk monitoring lingkungan kandang ayam dan kontrol otomatis sistem spray (penyemprotan). Menggunakan ESP-NOW untuk komunikasi wireless antar node.

---

## Arsitektur Sistem

### Node Types

1. **Gateway (GW)** - Central hub dan decision maker
2. **Nest** - Node sensor di dalam kandang
3. **Pump** - Node controller untuk sistem spray/pompa
4. **LMB (Lubang Masuk Burung)** - Node monitor di pintu masuk burung

### Komunikasi

- **Protocol**: ESP-NOW
- **Channel WiFi**: 6
- **Topology**: Star (semua node komunikasi dengan Gateway)
- **Encryption**: PMK (Primary Master Key) - opsional, saat ini disabled (all zeros)

---

## Spesifikasi Node

### 1. GATEWAY NODE

#### Fungsi Utama

- Menerima data telemetri dari semua Nest nodes
- Agregasi data sensor (mengambil nilai RH minimum sebagai worst-case)
- Decision making untuk kontrol pompa berdasarkan algoritma hysteresis
- Mengirim perintah kontrol ke Pump node

#### Komponen Hardware

- ESP32 DevKit V1
- **TIDAK ADA SENSOR** (hanya processing dan komunikasi)

#### Komponen Software

- **Files**:
  - `src/node_gateway/main.c` - Entry point
  - `src/node_gateway/gateway_task.c` - Core logic
  - `src/node_gateway/gateway_task.h` - Header

#### Konfigurasi

```c
#define ESPNOW_CHANNEL 6
static const uint8_t PMK[16] = {0};  // Encryption key (disabled)
static const uint8_t PUMP_MAC[6] = { 0x24, 0x6F, 0x28, 0xDD, 0xEE, 0xFF };  // MAC address pump node
```

#### Algoritma Kontrol (Hysteresis)

```c
Target RH: 80% - 90%
- Jika RH < 80% → Pompa ON
- Jika RH > 90% → Pompa OFF
- Antara 80-90% → Maintain status terakhir
```

#### Komunikasi

- **RX**: Menerima telemetri dari Nest (`sl_tel_nest_t`)
- **TX**: Mengirim kontrol ke Pump (`sl_ctrl_t`)
- **Interval Evaluasi**: 2 detik
- **Heartbeat Log**: Setiap 10 detik (5 siklus x 2s)

#### Message Handling

```c
// Received from Nest
void on_rx_cb(const uint8_t* mac, const uint8_t* data, int len, int rssi) {
  - Validasi versi dan tipe message
  - CRC16 verification
  - Agregasi RH minimum
  - Log data: site, floor, index, seq, temp, RH, NH3, RSSI
}

// Send to Pump
sl_ctrl_t {
  .ver = SL_VER
  .type = SL_MSG_CTRL
  .cmd = SL_CMD_SPRAYER_SET
  .value = 1/0  (ON/OFF)
  .crc16 = calculated
}
```

---

### 2. NEST NODE

#### Fungsi Utama

- Membaca sensor suhu dan kelembaban (SHT31)
- Membaca sensor gas NH3 (ADC)
- Mengirim telemetri ke Gateway secara periodik

#### Komponen Hardware

- ESP32 DevKit V1
- **SHT31** - I2C Temperature & Humidity sensor
- **MQ-135 / NH3 Sensor** - ADC based (GPIO34)

#### Komponen Software

- **Files**:
  - `src/node_nest/main.c` - Main task loop

#### Konfigurasi

```c
static const uint8_t GW_MAC[6] = { 0x4C, 0xC3, 0x82, 0xC4, 0xD2, 0x18 };  // Gateway MAC
#define ESPNOW_CHANNEL 6
static const uint8_t PMK[16] = {0};
```

#### Identifikasi Node

```c
m.site  = 1;   // ID Site/lokasi
m.floor = 1;   // Nomor lantai
m.index = 1;   // Index nest dalam floor
```

#### Sensor Reading

- **Interval**: Loop terus menerus (ditentukan oleh delay di akhir loop)
- **SHT31**: I2C, read temperature & humidity
- **NH3**: ADC oneshot mode, GPIO34, dengan kalibrasi line fitting

#### Telemetry Message

```c
sl_tel_nest_t {
  .ver = SL_VER
  .type = SL_MSG_TEL_NEST
  .seq = sequential counter
  .ts_ms = timestamp milliseconds
  .site = 1
  .floor = 1
  .index = 1
  .t_c = temperature celsius
  .rh = relative humidity %
  .nh3_ppm = NH3 concentration in ppm
  .rssi_hint = 0 (reserved)
  .crc16 = calculated
}
```

#### Komunikasi

- **TX**: Mengirim telemetri ke Gateway
- **Retry**: 3 kali jika gagal
- **Delay antar pengiriman**: 20ms \* (retry_count + 1)

---

### 3. PUMP NODE

#### Fungsi Utama

- Menerima perintah kontrol dari Gateway
- Mengaktifkan/menonaktifkan relay untuk pompa/sprayer

#### Komponen Hardware

- ESP32 DevKit V1
- **Relay Module** - GPIO untuk kontrol pompa

#### Komponen Software

- **Files**:
  - `src/node_pump/main.c` - Main task loop
  - `components/common_hal/hal_gpio_relay.*` - Relay control driver

#### Komunikasi

- **RX**: Menerima perintah kontrol dari Gateway (`sl_ctrl_t`)
- **Processing**:
  - Validasi message (ver, type, CRC16)
  - Parse command (SL_CMD_SPRAYER_SET)
  - Execute relay control

---

### 4. LMB NODE (Lubang Masuk Burung)

#### Fungsi Utama

- **Memutar suara panggilan burung** untuk menarik burung masuk ke sarang
- Menerima perintah kontrol audio dari Gateway
- Mengaktifkan/menonaktifkan audio playback

#### Komponen Hardware

- ESP32 DevKit V1
- **Audio Module** - Speaker/amplifier untuk suara panggilan burung
  - DAC/I2S untuk audio output
  - GPIO untuk kontrol amplifier/speaker

#### Komponen Software

- **Files**:
  - `src/node_lmb/main.c` - Main task loop
  - `components/common_hal/hal_audio.*` - Audio playback driver

#### Komunikasi

- **RX**: Menerima perintah kontrol dari Gateway (`sl_ctrl_t`)
- **Processing**:
  - Validasi message (ver, type, CRC16)
  - Parse command (misal: `SL_CMD_AUDIO_SET` atau `SL_CMD_CALL_BIRD`)
  - Execute audio playback control (play/stop suara panggilan)

#### Perbedaan dengan Node Nest

- **Nest**: Audio untuk kondisi dalam kandang (mungkin suara lingkungan nyaman)
- **LMB**: Audio khusus **suara panggilan burung** untuk menarik burung masuk ke lubang sarang

---

## Common Components

### 1. ESP-NOW Link (`components/common_net/espnow_link.*`)

#### Functions

```c
esp_err_t espnow_init(uint8_t channel, const uint8_t* pmk16);
esp_err_t espnow_add_peer(const uint8_t* mac, const uint8_t* lmk16);
esp_err_t espnow_send(const uint8_t* mac, const void* data, int len, int retry);
esp_err_t espnow_set_rx_cb(espnow_rx_cb cb);
```

#### Features

- WiFi STA mode initialization
- ESP-NOW initialization
- Peer management
- Send with retry mechanism
- RX callback registration

---

### 2. Frame Protocol (`components/common_core/swiftlead_frames.h`)

#### Message Types

```c
#define SL_VER 0x01
#define SL_MSG_TEL_NEST  0x10  // Telemetry from Nest
#define SL_MSG_CTRL      0x20  // Control message

#define SL_CMD_SPRAYER_SET 0x01  // Sprayer ON/OFF command
```

#### Telemetry Frame (Nest → Gateway)

```c
typedef struct {
  uint8_t  ver;
  uint8_t  type;
  uint16_t sequence_number;
  uint32_t timestamp_ms;
  uint32_t node_id;                  // Unique node identifier (matches backend DB)
  uint32_t sensor_id;                // Sensor identifier (optional, for multi-sensor)
  float    temperature_celsius;      // Temperature in Celsius
  float    relative_humidity;        // Relative humidity in %
  float    nh3_concentration_ppm;    // NH3 concentration in PPM
  int8_t   rssi_hint;
  uint16_t crc16;
} __attribute__((packed)) sl_tel_nest_t;
```

**Field Mapping to Backend:**

- `node_id` → `node.id` in database
- `sensor_id` → `sensor.id` in database
- `sequence_number` → For packet tracking
- `timestamp_ms` → Converted to `created_at` timestamp
- `temperature_celsius` → `sensor_reading.temperature`
- `relative_humidity` → `sensor_reading.humidity`
- `nh3_concentration_ppm` → `sensor_reading.nh3_level`

#### Control Frame (Gateway → Pump)

```c
typedef struct {
  uint8_t  ver;
  uint8_t  type;
  uint16_t sequence_number;
  uint32_t timestamp_ms;
  uint32_t target_node_id;     // Target node for control command
  uint8_t  command;
  uint8_t  value;
  uint16_t crc16;
} __attribute__((packed)) sl_ctrl_t;
```

**Field Mapping to Backend:**

- `target_node_id` → `node.id` in database (pump/LMB node)
- `command` → Command type (e.g., SL_CMD_SPRAYER_SET)
- `sequence_number` → For command tracking
- `timestamp_ms` → Command timestamp

#### CRC16 Function

```c
uint16_t sl_crc16(const void* data, size_t len);
```

---

### 3. Controller Logic (`components/common_core/controller.*`)

#### Function

```c
bool ctl_decide_pump(float rh_global);
```

#### Hysteresis Algorithm

```c
const float lo = 80.0f;  // RH threshold bawah
const float hi = 90.0f;  // RH threshold atas

Static state: on (bool)

Logic:
- if (!on && rh_global < 80.0) → on = true
- if (on && rh_global > 90.0) → on = false
- else → maintain current state

Return: on
```

---

### 4. HAL Drivers (`components/common_hal/`)

#### SHT31 I2C (`hal_i2c_sht31.*`)

```c
esp_err_t sht31_init(void);
esp_err_t sht31_read(sht31_data_t* data);

typedef struct {
  float temperature;  // Celsius
  float humidity;     // %RH
} sht31_data_t;
```

#### NH3 ADC (`hal_adc_nh3.*`)

```c
void  adc_nh3_init(void);
float adc_nh3_read_ppm(void);
```

- **GPIO**: GPIO34 (ADC1_CH6)
- **Attenuation**: ADC_ATTEN_DB_11
- **Calibration**: Line fitting enabled

#### GPIO Relay (`hal_gpio_relay.*`)

```c
void relay_init(gpio_num_t pin);
void relay_set(gpio_num_t pin, bool state);
```

---

## Build Configuration

### PlatformIO Environments

#### platformio.ini

```ini
[platformio]
default_envs = gateway
description  = Swiftlead ESP-NOW + MQTT (multi-node)

[env]
platform        = espressif32
board           = esp32dev
framework       = espidf
monitor_speed   = 115200
upload_speed    = 921600

[env:nest]
board_build.sdkconfig = sdkconfig.nest.defaults
build_flags = ${env.build_flags} -D ROLE_NEST

[env:gateway]
board_build.sdkconfig = sdkconfig.gw.defaults
build_flags = ${env.build_flags} -D ROLE_GATEWAY

[env:pump]
board_build.sdkconfig = sdkconfig.pump.defaults
build_flags = ${env.build_flags} -D ROLE_PUMP
```

### CMake Build Logic (`src/CMakeLists.txt`)

```cmake
# Environment detection
PIOENV_NAME = $ENV{PIOENV} or "nest"

# Source selection per environment
if (PIOENV_NAME == "nest"):
    NODE_DIR = node_nest
    NODE_SRCS = main.c
    REQUIRES = common_hal common_net common_core

elif (PIOENV_NAME == "gateway"):
    NODE_DIR = node_gateway
    NODE_SRCS = main.c + gateway_task.c
    REQUIRES = common_net common_core  # NO common_hal

elif (PIOENV_NAME == "pump"):
    NODE_DIR = node_pump
    NODE_SRCS = main.c
    REQUIRES = common_net common_core  # NO common_hal
```

### Component Dependencies

```
Gateway:
  └─ common_net (espnow_link)
  └─ common_core (swiftlead_frames, controller)

Nest:
  └─ common_hal (hal_i2c_sht31, hal_adc_nh3)
  └─ common_net (espnow_link)
  └─ common_core (swiftlead_frames)

Pump:
  └─ common_hal (hal_gpio_relay)
  └─ common_net (espnow_link)
  └─ common_core (swiftlead_frames)
```

---

## Data Flow

### Normal Operation Sequence

1. **Nest Node Loop**:

   ```
   Read SHT31 (temp, humidity) →
   Read NH3 sensor (ppm) →
   Build sl_tel_nest_t message →
   Calculate CRC16 →
   Send to Gateway via ESP-NOW (retry 3x) →
   Delay (loop interval)
   ```

2. **Gateway Processing**:

   ```
   Receive sl_tel_nest_t from Nest →
   Validate (ver, type, CRC) →
   Extract RH value →
   Update RH_min_window (worst case) →
   Log telemetry data →

   Every 2 seconds:
     Calculate decision from RH_min →
     If state changed:
       Build sl_ctrl_t message →
       Add Pump as peer →
       Send to Pump (retry 3x) →
       Log control action
     Reset RH_min_window = 100.0
   ```

3. **Pump Node**:
   ```
   Receive sl_ctrl_t from Gateway →
   Validate (ver, type, CRC) →
   Parse command (SL_CMD_SPRAYER_SET) →
   Control relay (ON/OFF) →
   Log action
   ```

---

## Network Configuration

### MAC Addresses (Hardcoded - PERLU DIGANTI)

```c
// Gateway MAC (di Nest)
static const uint8_t GW_MAC[6] = { 0x4C, 0xC3, 0x82, 0xC4, 0xD2, 0x18 };

// Pump MAC (di Gateway)
static const uint8_t PUMP_MAC[6] = { 0x24, 0x6F, 0x28, 0xDD, 0xEE, 0xFF };
```

**PENTING**: MAC address harus disesuaikan dengan MAC address real device!
Cara cek: Monitor serial saat boot, lihat log `wifi:mode : sta (xx:xx:xx:xx:xx:xx)`

### Encryption (PMK/LMK)

```c
static const uint8_t PMK[16] = {0};  // Disabled (all zeros)
```

Untuk enable encryption, isi dengan 16-byte key yang sama di semua node.

---

## Debug & Monitoring

### Log Tags

```c
Gateway: "GW"
Nest:    "NEST"
Pump:    (belum didefinisikan)
ESP-NOW: "ESPNOW"
HAL:     "HAL_SHT31", "HAL_NH3", "HAL_RELAY"
```

### Important Logs

#### Gateway

```
I (xxx) GW: Gateway running... waiting for nest telemetry (RH_min=XX.XX)
I (xxx) GW: TEL site=X fl=X idx=X seq=X T=XX.XX RH=XX.XX NH3=XX.XX rssi=XX
I (xxx) GW: CTRL SPRAYER -> ON/OFF (RH_global=XX.XX)
I (xxx) GW: send CTRL fail
```

#### Nest

```
I (xxx) NEST: ====================================
I (xxx) NEST:       NEST NODE - STARTING
I (xxx) NEST: ====================================
I (xxx) HAL_SHT31: SHT31 initialized
I (xxx) HAL_NH3: ADC calibration (line fitting) enabled
I (xxx) HAL_NH3: NH3 ADC initialized (GPIO34, oneshot)
I (xxx) ESPNOW: Init OK (ch=6)
```

#### ESP-NOW

```
I (xxx) ESPNOW: ============ ESP-NOW INIT CALLED ============
I (xxx) ESPNOW: This will show which firmware is running
I (xxx) ESPNOW: Init OK (ch=6)
```

---

## Known Issues

### 1. Build System Issue

**Problem**: PlatformIO ESP-IDF framework kadang tidak memilih source files yang benar saat build multi-environment project.

**Symptoms**:

- Build untuk environment `gateway` tapi yang ter-compile adalah kode `nest`
- Log menunjukkan "NEST NODE - STARTING" padahal build `-e gateway`

**Possible Causes**:

- CMake cache tidak ter-refresh
- `default_envs` di platformio.ini mempengaruhi build
- ESP-IDF build system issue dengan environment switching

**Workarounds**:

```bash
# 1. Full clean sebelum build
pio run -e gateway -t fullclean
pio run -e gateway -t upload

# 2. Hapus build directory manual
Remove-Item -Recurse -Force .pio\build\gateway
pio run -e gateway -t upload

# 3. Ganti default_envs di platformio.ini sesuai target
default_envs = gateway  # untuk build gateway
default_envs = nest     # untuk build nest
```

### 2. MAC Address Hardcoded

**Problem**: MAC address di-hardcode di source code, harus manual diganti setiap kali ganti device.

**Solution**: Implement auto-discovery atau configuration file.

### 3. IntelliSense Errors

**Problem**: VS Code IntelliSense menunjukkan error "cannot open source file" meskipun build sukses.

**Solution**:

```bash
# Generate compile_commands.json
pio run -e gateway -t compiledb

# Reload IntelliSense
Ctrl+Shift+P → "C/C++: Rescan Workspace"
```

---

## Development Workflow

### Build & Upload

#### Gateway

```bash
pio run -e gateway -t upload
pio device monitor -p COM4 -b 115200
```

#### Nest

```bash
pio run -e nest -t upload
pio device monitor -p COM5 -b 115200
```

#### Pump

```bash
pio run -e pump -t upload
pio device monitor -p COM6 -b 115200
```

### Testing Full System

1. **Flash semua nodes**:

   - Gateway ke ESP32 #1 (COM4)
   - Nest ke ESP32 #2 (COM5)
   - Pump ke ESP32 #3 (COM6)

2. **Update MAC addresses**:

   - Boot Gateway, catat MAC dari log
   - Update `GW_MAC` di `src/node_nest/main.c`
   - Boot Pump, catat MAC dari log
   - Update `PUMP_MAC` di `src/node_gateway/gateway_task.c`
   - Rebuild dan upload ulang

3. **Monitor**:

   - Gateway: Lihat telemetri masuk dan keputusan kontrol
   - Nest: Lihat data sensor yang dikirim
   - Pump: Lihat perintah yang diterima

4. **Test skenario**:
   - Simulasi RH rendah (< 80%) → Pump harus ON
   - Simulasi RH tinggi (> 90%) → Pump harus OFF
   - Simulasi RH medium (80-90%) → Pump maintain state

---

## Future Enhancements

### Prioritas Tinggi

1. Fix build system issue (CMake configuration)
2. Implement auto MAC address discovery
3. Add proper error handling dan recovery
4. Implement MQTT integration untuk remote monitoring

### Prioritas Sedang

1. Multi-nest support dengan aggregation yang lebih baik
2. Configurable thresholds (tidak hardcoded)
3. Data logging ke SD card atau cloud
4. OTA (Over-The-Air) firmware update

### Prioritas Rendah

1. Web interface untuk configuration
2. Battery monitoring untuk node wireless
3. Advanced analytics dan ML prediction
4. Integration dengan sistem farm management

---

## Hardware Requirements

### Minimum per Node

#### Gateway

- ESP32 DevKit V1
- USB power supply 5V/1A
- Antena (built-in ESP32)

#### Nest

- ESP32 DevKit V1
- SHT31 I2C sensor module
- MQ-135 atau NH3 sensor analog
- Breadboard & jumper wires
- USB power supply 5V/1A

#### Pump

- ESP32 DevKit V1
- Relay module (5V atau 3.3V)
- Pompa/sprayer (sesuai relay rating)
- Power supply untuk pompa
- USB power supply 5V/1A untuk ESP32

### Wiring

#### Nest - SHT31

```
ESP32     SHT31
3.3V  →   VCC
GND   →   GND
GPIO21→   SDA (default I2C)
GPIO22→   SCL (default I2C)
```

#### Nest - NH3 Sensor

```
ESP32     Sensor
3.3V  →   VCC (or 5V jika ada pin)
GND   →   GND
GPIO34→   AOUT (analog output)
```

#### Pump - Relay

```
ESP32     Relay
3.3V  →   VCC
GND   →   GND
GPIOx →   IN (sesuai konfigurasi di code)
```

---

## License & Credits

**Project**: Swiftlead - Smart Poultry Farm Monitoring
**Framework**: ESP-IDF 5.5.0
**Platform**: ESP32
**Build Tool**: PlatformIO

---

**Last Updated**: October 26, 2025
**Version**: 1.0
