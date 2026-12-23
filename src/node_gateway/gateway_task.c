#include "gateway_task.h"
#include "controller.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_system.h"
#include "espnow_link.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "mqtt_manager.h"
#include "mqtt_topics.h"
#include "swiftlead_frames.h"
#include "wifi_config.h"
#include <string.h>
#include <math.h>

static const char *TAG = "GW";

static const uint8_t PMK[16] = ESPNOW_PMK;
static const uint8_t LMK[16] = ESPNOW_LMK;
static const uint8_t PUMP_MAC[6] = {0x4C, 0xC3, 0x82, 0xBF, 0x05, 0x58};
static const uint8_t NEST_MAC[6] = {0xCC, 0xDB, 0xA7, 0x3D, 0xE8, 0x5C};
static const uint8_t LMB_MAC[6] = {0x4C, 0xC3, 0x82, 0xC4, 0x4F, 0x78};

// ---- Status LEDs ----
#define LED_RED_GPIO GPIO_NUM_25
#define LED_GREEN_GPIO GPIO_NUM_26

static void led_init(void) {
  gpio_reset_pin(LED_RED_GPIO);
  gpio_reset_pin(LED_GREEN_GPIO);
  gpio_set_direction(LED_RED_GPIO, GPIO_MODE_OUTPUT);
  gpio_set_direction(LED_GREEN_GPIO, GPIO_MODE_OUTPUT);
  gpio_set_level(LED_RED_GPIO, 0);
  gpio_set_level(LED_GREEN_GPIO, 0);
}

// ---- Queue-based RX (avoids blocking in WiFi task context) ----
typedef struct {
  uint8_t mac[6];
  sl_tel_nest_t tel;
  int rssi;
} gw_rx_item_t;

#define RX_QUEUE_LEN 8
static QueueHandle_t rx_queue = NULL;

// State
static float rh_min_window = 100.0f;
static uint16_t ctrl_seq = 0;
static portMUX_TYPE rh_mux = portMUX_INITIALIZER_UNLOCKED;

// Health tracking
static uint32_t last_rx_tick = 0;
static uint32_t total_rx_count = 0;
static uint32_t boot_tick = 0;

// Forward declarations
static void send_pump_command(bool state);
static void send_audio_command(const uint8_t *target_mac, uint8_t command,
                               uint8_t value);
static void process_rx_item(const gw_rx_item_t *item);
static void publish_health(void);

// ESP-NOW RX callback — lightweight, only enqueues data
static void on_rx_cb(const uint8_t *mac, const uint8_t *data, int len,
                     int rssi) {
  // Handle ping frames (channel discovery / heartbeat)
  if (len == sizeof(sl_ping_t)) {
    sl_ping_t *ping = (sl_ping_t *)data;
    if (ping->ver == SL_VER && ping->type == SL_MSG_PING) {
      uint16_t calc_crc = sl_crc16(data, sizeof(sl_ping_t) - 2);
      if (calc_crc == ping->crc16) {
        ESP_LOGI(TAG, "PING from %02X:%02X:%02X:%02X:%02X:%02X node_id=%lu",
                 mac[0], mac[1], mac[2], mac[3], mac[4], mac[5], ping->node_id);
        // MAC-level ACK is sent automatically — no further action needed
        return;
      }
    }
  }

  // Handle telemetry frames
  if (len != sizeof(sl_tel_nest_t)) {
    return;
  }

  sl_tel_nest_t *m = (sl_tel_nest_t *)data;

  // Quick validation before queuing
  if (m->ver != SL_VER || m->type != SL_MSG_TEL_NEST) {
    return;
  }

  uint16_t calc_crc = sl_crc16(data, sizeof(sl_tel_nest_t) - 2);
  if (calc_crc != m->crc16) {
    return;
  }

  // Copy to queue item (non-blocking)
  gw_rx_item_t item;
  memcpy(item.mac, mac, 6);
  memcpy(&item.tel, m, sizeof(sl_tel_nest_t));
  item.rssi = rssi;

  if (xQueueSend(rx_queue, &item, 0) != pdTRUE) {
    ESP_LOGW(TAG, "RX queue full, dropping packet");
  }
}

// Process a received telemetry item (called from gateway task context)
static void process_rx_item(const gw_rx_item_t *item) {
  const sl_tel_nest_t *m = &item->tel;

  if (!isfinite(m->temperature_celsius) || !isfinite(m->relative_humidity) ||
      !isfinite(m->nh3_concentration_ppm) || m->relative_humidity < 0 ||
      m->relative_humidity > 100 || m->nh3_concentration_ppm < 0) return;

  // Format MAC address
  char esp32_uid[18];
  snprintf(esp32_uid, sizeof(esp32_uid), "%02X:%02X:%02X:%02X:%02X:%02X",
           item->mac[0], item->mac[1], item->mac[2], item->mac[3], item->mac[4],
           item->mac[5]);

  ESP_LOGI(TAG, "TEL MAC=%s node_id=%lu seq=%d T=%.2f RH=%.2f NH3=%.2f rssi=%d",
           esp32_uid, m->node_id, m->sequence_number, m->temperature_celsius,
           m->relative_humidity, m->nh3_concentration_ppm, item->rssi);

  // Get current Unix timestamp (NTP synced)
  uint32_t unix_timestamp = mqtt_get_timestamp();

  // Publish to MQTT (or buffer if offline)
  mqtt_publish_telemetry(item->mac, m->temperature_celsius,
                         m->relative_humidity, m->nh3_concentration_ppm,
                         item->rssi, unix_timestamp, m->sequence_number);

  // Update health tracking
  last_rx_tick = xTaskGetTickCount();
  total_rx_count++;

  // Update RH minimum (worst case) — skip invalid readings
  if (m->relative_humidity > 1.0f && m->temperature_celsius > -40.0f) {
    portENTER_CRITICAL(&rh_mux);
    if (m->relative_humidity < rh_min_window) {
      rh_min_window = m->relative_humidity;
    }
    portEXIT_CRITICAL(&rh_mux);
  } else {
    ESP_LOGW(TAG, "Ignoring invalid sensor data (T=%.2f RH=%.2f)",
             m->temperature_celsius, m->relative_humidity);
  }
}

// Publish gateway health info to MQTT
static void publish_health(void) {
  if (!mqtt_is_connected()) {
    return;
  }

  uint32_t now_tick = xTaskGetTickCount();
  uint32_t uptime_sec = (now_tick - boot_tick) / configTICK_RATE_HZ;
  uint32_t last_rx_ago_sec =
      last_rx_tick > 0 ? (now_tick - last_rx_tick) / configTICK_RATE_HZ : 0;

  ESP_LOGI(TAG,
           "HEALTH: uptime=%lus wifi_ch=%d mqtt_recon=%lu rx=%lu "
           "last_rx=%lus_ago rh_min=%.2f buf=%d",
           uptime_sec, mqtt_get_wifi_channel(), mqtt_get_reconnect_count(),
           total_rx_count, last_rx_ago_sec, rh_min_window,
           mqtt_get_buffer_count());
}

// MQTT Command callback — routes commands based on topic and action
static void on_mqtt_cmd(const char *topic, const char *action, int value) {
  if (!topic || !action || value < 0 || value > UINT8_MAX) return;
  ESP_LOGI(TAG, "MQTT CMD: topic=%s action=%s value=%d", topic, action, value);

  // Commands on swiftlead/cmd/pump/set
  if (strcmp(topic, MQTT_TOPIC_PUMP) == 0) {
    if (strcmp(action, "sprayer_set") == 0) {
      if (value == 0 || value == 1) send_pump_command(value == 1);
    }
    // Legacy: action="on"/"off"
    else if (strcmp(action, "on") == 0 || strcmp(action, "off") == 0) {
      send_pump_command(strcmp(action, "on") == 0);
    } else {
      ESP_LOGW(TAG, "Unknown pump action: %s", action);
    }
  }
  // Commands on swiftlead/cmd/lmb/set
  else if (strcmp(topic, MQTT_TOPIC_LMB) == 0) {
    if (strcmp(action, "audio_set_lmb") == 0) {
      send_audio_command(LMB_MAC, SL_CMD_AUDIO_SET, (uint8_t)value);
    } else if (strcmp(action, "audio_set_nest") == 0) {
      send_audio_command(NEST_MAC, SL_CMD_AUDIO_SET, (uint8_t)value);
    } else if (strcmp(action, "call_bird") == 0) {
      send_audio_command(NEST_MAC, SL_CMD_CALL_BIRD, (uint8_t)value);
      send_audio_command(LMB_MAC, SL_CMD_CALL_BIRD, (uint8_t)value);
    } else {
      ESP_LOGW(TAG, "Unknown audio action: %s", action);
    }
  } else {
    ESP_LOGW(TAG, "Unknown command topic: %s", topic);
  }
}

// Send command to Pump via ESP-NOW
static void send_pump_command(bool state) {
  ESP_LOGI(TAG, "MANUAL CTRL SPRAYER -> %s", state ? "ON" : "OFF");

  // Build control message
  sl_ctrl_t ctrl = {0};
  ctrl.ver = SL_VER;
  ctrl.type = SL_MSG_CTRL;
  ctrl.sequence_number = ctrl_seq++;
  ctrl.timestamp_ms = mqtt_get_timestamp();
  ctrl.target_node_id = 0; // 0 = broadcast to all pumps
  ctrl.command = SL_CMD_SPRAYER_SET;
  ctrl.value = state ? 1 : 0;
  ctrl.crc16 = sl_crc16(&ctrl, sizeof(sl_ctrl_t) - 2);

  // Send (peer already added during init)
  esp_err_t ret = espnow_send(PUMP_MAC, &ctrl, sizeof(ctrl), 3);

  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "send CTRL fail");
  } else {
    ESP_LOGI(TAG, "Command sent to Pump successfully");
  }
}

// Send audio command to Nest or LMB via ESP-NOW
static void send_audio_command(const uint8_t *target_mac, uint8_t command,
                               uint8_t value) {
  char mac_str[18];
  snprintf(mac_str, sizeof(mac_str), "%02X:%02X:%02X:%02X:%02X:%02X",
           target_mac[0], target_mac[1], target_mac[2], target_mac[3],
           target_mac[4], target_mac[5]);

  ESP_LOGI(TAG, "AUDIO CMD -> %s cmd=0x%02X val=%d", mac_str, command, value);

  sl_ctrl_t ctrl = {0};
  ctrl.ver = SL_VER;
  ctrl.type = SL_MSG_CTRL;
  ctrl.sequence_number = ctrl_seq++;
  ctrl.timestamp_ms = mqtt_get_timestamp();
  ctrl.target_node_id = 0;
  ctrl.command = command;
  ctrl.value = value;
  ctrl.crc16 = sl_crc16(&ctrl, sizeof(sl_ctrl_t) - 2);

  esp_err_t ret = espnow_send(target_mac, &ctrl, sizeof(ctrl), 3);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "Send audio CTRL to %s failed", mac_str);
  } else {
    ESP_LOGI(TAG, "Audio command sent to %s", mac_str);
  }
}

static void gateway_task(void *arg) {
  ESP_LOGI(TAG, "====================================");
  ESP_LOGI(TAG, "    GATEWAY NODE - STARTING");
  ESP_LOGI(TAG, "====================================");

  boot_tick = xTaskGetTickCount();

  // Initialize LEDs
  led_init();
  gpio_set_level(LED_RED_GPIO, 1); // Red ON during init
  gpio_set_level(LED_GREEN_GPIO, 0);

  // Refuse placeholder keys before registering any actuator peers.
  const uint8_t unset[16] = {0};
  if (!memcmp(PMK, unset, 16) || !memcmp(LMK, unset, 16) || !memcmp(PMK, LMK, 16)) {
    ESP_LOGE(TAG, "Provision distinct ESP-NOW keys before use");
    vTaskDelete(NULL);
    return;
  }

  // Create RX queue before anything sends data
  rx_queue = xQueueCreate(RX_QUEUE_LEN, sizeof(gw_rx_item_t));
  assert(rx_queue != NULL);

  // Initialize WiFi
  ESP_LOGI(TAG, "Initializing WiFi...");
  ESP_ERROR_CHECK(mqtt_wifi_init(WIFI_SSID, WIFI_PASS));

  // Poll for WiFi connection (max 30s)
  ESP_LOGI(TAG, "Waiting for WiFi...");
  for (int i = 0; i < 60; i++) {
    if (mqtt_wifi_is_connected())
      break;
    vTaskDelay(pdMS_TO_TICKS(500));
  }
  if (!mqtt_wifi_is_connected()) {
    ESP_LOGW(TAG, "WiFi not connected yet, continuing anyway...");
  } else {
    ESP_LOGI(TAG, "WiFi connected on channel %d", mqtt_get_wifi_channel());
  }

  // Initialize NTP for time synchronization
  ESP_LOGI(TAG, "Initializing NTP...");
  mqtt_sntp_init("WIB-7"); // Jakarta timezone (UTC+7)

  // Initialize ESP-NOW with encryption
  ESP_LOGI(TAG, "Initializing ESP-NOW (encrypted)...");
  ESP_ERROR_CHECK(espnow_init(ESPNOW_CHANNEL, PMK));
  ESP_ERROR_CHECK(espnow_set_rx_cb(on_rx_cb));

  // Add peers with LMK for encrypted communication
  ESP_ERROR_CHECK(espnow_add_peer(PUMP_MAC, LMK));
  ESP_ERROR_CHECK(espnow_add_peer(NEST_MAC, LMK));
  ESP_ERROR_CHECK(espnow_add_peer(LMB_MAC, LMK));

  // Set MQTT command callback BEFORE MQTT init
  ESP_LOGI(TAG, "Registering MQTT command callback...");
  mqtt_set_command_callback(on_mqtt_cmd);

  // Initialize MQTT with TLS (will auto-retry if broker not ready)
  ESP_LOGI(TAG, "Initializing MQTT (TLS)...");
  ESP_ERROR_CHECK(mqtt_client_init(
      MQTT_BROKER_URI,
      strstr(MQTT_BROKER_URI, "mqtts://") ? MQTT_CA_CERT : NULL));

  // Poll for MQTT connection (max 15s)
  ESP_LOGI(TAG, "Waiting for MQTT...");
  for (int i = 0; i < 30; i++) {
    if (mqtt_is_connected())
      break;
    vTaskDelay(pdMS_TO_TICKS(500));
  }
  if (!mqtt_is_connected()) {
    ESP_LOGW(TAG, "MQTT not connected yet, will auto-reconnect...");
  }

  ESP_LOGI(TAG, "====================================");
  ESP_LOGI(TAG, "Gateway initialization complete!");
  ESP_LOGI(TAG, "ESP-NOW encryption: ENABLED");
  ESP_LOGI(TAG, "MQTT buffer size:   %d entries", MQTT_BUFFER_SIZE);
  ESP_LOGI(TAG, "No-data timeout:    %d ms", GW_NO_DATA_TIMEOUT_MS);
  ESP_LOGI(TAG, "WiFi channel:       %d", mqtt_get_wifi_channel());
  ESP_LOGI(TAG, "====================================");

  // Init done — red OFF, green ON
  gpio_set_level(LED_RED_GPIO, 0);
  gpio_set_level(LED_GREEN_GPIO, 1);

  int cycle = 0;
#if GW_LOCAL_PUMP_CONTROL
  static bool last_state = false;
#endif
  bool no_data_warned = false;

  while (1) {
    vTaskDelay(pdMS_TO_TICKS(GW_CTRL_LOOP_MS));
    cycle++;

    // --- Process all queued RX items (safe in task context) ---
    gw_rx_item_t rx_item;
    int rx_this_cycle = 0;
    while (xQueueReceive(rx_queue, &rx_item, 0) == pdTRUE) {
      process_rx_item(&rx_item);
      rx_this_cycle++;
      no_data_warned = false; // Reset warning flag on data received
    }

    // --- No-data watchdog ---
    if (last_rx_tick > 0) {
      uint32_t elapsed_ms =
          (xTaskGetTickCount() - last_rx_tick) * portTICK_PERIOD_MS;
      if (elapsed_ms > GW_NO_DATA_TIMEOUT_MS && !no_data_warned) {
        ESP_LOGW(TAG, "⚠️  NO DATA from sensor nodes for %lu seconds!",
                 elapsed_ms / 1000);
        ESP_LOGW(TAG, "    Possible causes: ESP-NOW channel mismatch, node "
                      "offline, or sensor failure");
        ESP_LOGW(TAG, "    Current WiFi channel: %d  |  Total RX: %lu",
                 mqtt_get_wifi_channel(), total_rx_count);
        no_data_warned = true;
      }
    }

    // Heartbeat + LED status + health publish
    if (cycle % GW_HEARTBEAT_CYCLES == 0) {
      // Publish health info
      publish_health();

      // Update LED based on MQTT connection status
      if (mqtt_is_connected()) {
        gpio_set_level(LED_RED_GPIO, 0);
        gpio_set_level(LED_GREEN_GPIO, 1); // Green = MQTT OK
      } else {
        gpio_set_level(LED_RED_GPIO, 1); // Red = MQTT disconnected
        gpio_set_level(LED_GREEN_GPIO, 0);
      }
    }

#if GW_LOCAL_PUMP_CONTROL
    // Standalone control must never override backend manual commands.
    float rh_snapshot;
    portENTER_CRITICAL(&rh_mux);
    rh_snapshot = rh_min_window;
    portEXIT_CRITICAL(&rh_mux);

    // Only make decision if we have valid telemetry data
    if (rh_snapshot < 100.0f) {
      // Make control decision based on RH_min
      bool should_be_on = ctl_decide_pump(rh_snapshot);

      // Send control command if state changed
      if (should_be_on != last_state) {
        ESP_LOGI(TAG, "AUTO CTRL based on RH=%.2f", rh_snapshot);
        send_pump_command(should_be_on);
        last_state = should_be_on;

        // Reset RH window after control action
        portENTER_CRITICAL(&rh_mux);
        rh_min_window = 100.0f;
        portEXIT_CRITICAL(&rh_mux);
      }
    }
#endif
  }
}

void gateway_task_start(void) {
  xTaskCreate(gateway_task, "gateway_task", 12288, NULL, 5, NULL);
}
