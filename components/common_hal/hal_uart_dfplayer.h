#ifndef HAL_UART_DFPLAYER_H
#define HAL_UART_DFPLAYER_H

#include "esp_err.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief DFPlayer Mini UART HAL Driver
 *
 * Communicates with DFPlayer Mini MP3 module via UART (9600 baud).
 * Protocol: 10-byte command frames.
 *
 * Wiring:
 *   ESP32 TX → DFPlayer RX (via 1kΩ resistor recommended)
 *   ESP32 RX → DFPlayer TX
 *   DFPlayer VCC → 5V
 *   DFPlayer GND → GND
 *   Speaker → SPK_1 / SPK_2
 *   SD card with numbered MP3 files (0001.mp3, 0002.mp3, ...)
 */

// DFPlayer commands
#define DFPLAYER_CMD_PLAY_NEXT      0x01
#define DFPLAYER_CMD_PLAY_PREV      0x02
#define DFPLAYER_CMD_PLAY_TRACK     0x03  // param = track number (1-2999)
#define DFPLAYER_CMD_VOL_UP         0x04
#define DFPLAYER_CMD_VOL_DOWN       0x05
#define DFPLAYER_CMD_SET_VOLUME     0x06  // param = 0-30
#define DFPLAYER_CMD_SET_EQ         0x07  // param = 0-5 (Normal/Pop/Rock/Jazz/Classic/Bass)
#define DFPLAYER_CMD_SET_SOURCE     0x09  // param = 1(U), 2(TF/SD)
#define DFPLAYER_CMD_STANDBY        0x0A
#define DFPLAYER_CMD_NORMAL         0x0B
#define DFPLAYER_CMD_RESET          0x0C
#define DFPLAYER_CMD_PLAY           0x0D  // Resume
#define DFPLAYER_CMD_PAUSE          0x0E
#define DFPLAYER_CMD_PLAY_FOLDER    0x0F  // param high=folder(01-99), low=track(1-255)
#define DFPLAYER_CMD_STOP           0x16
#define DFPLAYER_CMD_LOOP_TRACK     0x19  // param = track number (loop single track)
#define DFPLAYER_CMD_SET_DAC        0x1A  // param = 0(enable DAC), 1(disable DAC)

// Playback source
#define DFPLAYER_SRC_USB    1
#define DFPLAYER_SRC_SD     2

// EQ presets
#define DFPLAYER_EQ_NORMAL  0
#define DFPLAYER_EQ_POP     1
#define DFPLAYER_EQ_ROCK    2
#define DFPLAYER_EQ_JAZZ    3
#define DFPLAYER_EQ_CLASSIC 4
#define DFPLAYER_EQ_BASS    5

/**
 * @brief Initialize DFPlayer Mini on UART
 *
 * @param uart_num UART port number (UART_NUM_1 or UART_NUM_2)
 * @param tx_pin   GPIO pin for TX (ESP32 → DFPlayer RX)
 * @param rx_pin   GPIO pin for RX (DFPlayer TX → ESP32)
 * @return esp_err_t ESP_OK on success
 */
esp_err_t dfplayer_init(uart_port_t uart_num, gpio_num_t tx_pin, gpio_num_t rx_pin);

/**
 * @brief Send raw command to DFPlayer
 *
 * @param cmd     Command byte
 * @param param   16-bit parameter
 * @return esp_err_t ESP_OK on success
 */
esp_err_t dfplayer_send_cmd(uint8_t cmd, uint16_t param);

/**
 * @brief Play a specific track by number
 *        Track files on SD: 0001.mp3, 0002.mp3, etc.
 *
 * @param track Track number (1-2999)
 * @return esp_err_t ESP_OK on success
 */
esp_err_t dfplayer_play_track(uint16_t track);

/**
 * @brief Play track from a specific folder
 *        Folder/file on SD: /01/001.mp3, /02/005.mp3, etc.
 *
 * @param folder Folder number (1-99)
 * @param track  Track number within folder (1-255)
 * @return esp_err_t ESP_OK on success
 */
esp_err_t dfplayer_play_folder(uint8_t folder, uint8_t track);

/**
 * @brief Set volume level
 *
 * @param volume Volume level (0-30)
 * @return esp_err_t ESP_OK on success
 */
esp_err_t dfplayer_set_volume(uint8_t volume);

/**
 * @brief Stop playback
 * @return esp_err_t ESP_OK on success
 */
esp_err_t dfplayer_stop(void);

/**
 * @brief Pause playback
 * @return esp_err_t ESP_OK on success
 */
esp_err_t dfplayer_pause(void);

/**
 * @brief Resume playback
 * @return esp_err_t ESP_OK on success
 */
esp_err_t dfplayer_resume(void);

/**
 * @brief Loop a single track continuously
 *
 * @param track Track number to loop
 * @return esp_err_t ESP_OK on success
 */
esp_err_t dfplayer_loop_track(uint16_t track);

/**
 * @brief Reset the DFPlayer module
 * @return esp_err_t ESP_OK on success
 */
esp_err_t dfplayer_reset(void);

#ifdef __cplusplus
}
#endif

#endif // HAL_UART_DFPLAYER_H
