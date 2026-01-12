# Compile-Time Flags Report

This document is a template. Sections marked with `COMPILE_FLAG_REPORT` markers are auto-updated by `tools/compile_flags_report.py`.

## How to update

- Update this doc:
  - `python3 tools/compile_flags_report.py md --out docs/compile-time-flags.md`
- Print active flags during a build (example):
  - `python3 tools/compile_flags_report.py build --board cyd-v2`

## Flags (generated)

<!-- BEGIN COMPILE_FLAG_REPORT:FLAGS -->
Total flags: 37

### Features (HAS_*)

- **HAS_BACKLIGHT** default: `false` — Enable backlight control (typically via PWM).
- **HAS_BUILTIN_LED** default: `false` — Enable built-in status LED support.
- **HAS_BUTTON** default: `(no default)` — Enable user/KEY button input.
- **HAS_DISPLAY** default: `false` — Enable display + LVGL UI support.
- **HAS_IMAGE_API** default: `false` — Enable Image API endpoints (JPEG upload/download/display).
- **HAS_MQTT** default: `true` — Enable MQTT and Home Assistant integration.
- **HAS_SD_CARD** default: `(no default)` — Enable SD card support.
- **HAS_TOUCH** default: `false` — Enable touch input support.

### Selectors (*_DRIVER)

- **DISPLAY_DRIVER** default: `DISPLAY_DRIVER_TFT_ESPI` (values: DISPLAY_DRIVER_ARDUINO_GFX, DISPLAY_DRIVER_ESP_PANEL, DISPLAY_DRIVER_ST7789V2, DISPLAY_DRIVER_TFT_ESPI) — Select the display HAL backend (one of the DISPLAY_DRIVER_* constants).
- **TOUCH_DRIVER** default: `TOUCH_DRIVER_XPT2046` (values: TOUCH_DRIVER_AXS15231B, TOUCH_DRIVER_CST816S_ESP_PANEL, TOUCH_DRIVER_XPT2046) — Select the touch HAL backend (one of the TOUCH_DRIVER_* constants).

### Hardware (Pins)

- **BUTTON_PIN** default: `(no default)` — GPIO pin for the user/KEY button.
- **IT8951_BUSY_PIN** default: `(no default)` — IT8951 busy pin (panel controller busy signal).
- **IT8951_CS_PIN** default: `(no default)` — IT8951 chip select pin.
- **IT8951_DC_PIN** default: `(no default)` — IT8951 D/C (data/command) pin.
- **IT8951_RST_PIN** default: `(no default)` — IT8951 reset pin.
- **LED_PIN** default: `2` — GPIO for the built-in LED (only used when HAS_BUILTIN_LED is true).
- **SD_CS_PIN** default: `(no default)` — SD card SPI chip select pin.
- **SD_MISO_PIN** default: `(no default)` — SD card SPI MISO pin.
- **SD_MOSI_PIN** default: `(no default)` — SD card SPI MOSI pin.
- **SD_POWER_EN_PIN** default: `(no default)` — SD card power enable pin.
- **SD_SCK_PIN** default: `(no default)` — SD card SPI SCK pin.

### Limits & Tuning

- **IMAGE_API_DECODE_HEADROOM_BYTES** default: `(50 * 1024)` — Extra free RAM required for decoding (bytes).
- **IMAGE_API_DEFAULT_TIMEOUT_MS** default: `10000` — Default image display timeout in milliseconds.
- **IMAGE_API_MAX_SIZE_BYTES** default: `(100 * 1024)` — Max bytes accepted for full image uploads (JPEG).
- **IMAGE_API_MAX_TIMEOUT_MS** default: `(86400UL * 1000UL)` — Maximum image display timeout in milliseconds.
- **IMAGE_STRIP_BATCH_MAX_ROWS** default: `16` — Max rows batched per LCD transaction when decoding JPEG strips.
- **LVGL_BUFFER_PREFER_INTERNAL** default: `false` — Prefer internal RAM over PSRAM for LVGL draw buffer allocation.
- **LVGL_BUFFER_SIZE** default: `(DISPLAY_WIDTH * 10)` — LVGL draw buffer size in pixels (larger = faster, more RAM).
- **LVGL_TICK_PERIOD_MS** default: `5` — LVGL tick period in milliseconds.
- **WIFI_MAX_ATTEMPTS** default: `3` — Maximum WiFi connection attempts at boot before falling back.

### Other

- **EINK_IT8951_TIMING** default: `(no default)` — Enable detailed renderer timing logs for IT8951.
- **IT8951_VCOM** default: `(no default)` — IT8951 VCOM setting.
- **LED_ACTIVE_HIGH** default: `true` — LED polarity: true if HIGH turns the LED on.
- **PHOTOFRAME_SLEEP_SECONDS** default: `(no default)` — Photoframe deep sleep duration (seconds).
- **PROJECT_DISPLAY_NAME** default: `"ESP32 Device"` — Human-friendly project name used in the web UI and device name (can be set by build system).
- **SD_POWER_EN_ACTIVE_HIGH** default: `(no default)` — SD power enable polarity: true if HIGH powers the SD card.
- **TFT_BACKLIGHT_PWM_CHANNEL** default: `0` — LEDC channel used for backlight PWM.
<!-- END COMPILE_FLAG_REPORT:FLAGS -->

## Board Matrix: Features (generated)

Legend: ✅ = enabled/true, blank = disabled/false, ? = unknown/undefined

<!-- BEGIN COMPILE_FLAG_REPORT:MATRIX_FEATURES -->
| board-name | HAS_BACKLIGHT | HAS_BUILTIN_LED | HAS_BUTTON | HAS_DISPLAY | HAS_IMAGE_API | HAS_MQTT | HAS_SD_CARD | HAS_TOUCH |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| esp32s2-photoframe-it8951 |  |  | ✅ |  |  |  | ✅ |  |
<!-- END COMPILE_FLAG_REPORT:MATRIX_FEATURES -->

## Board Matrix: Selectors (generated)

<!-- BEGIN COMPILE_FLAG_REPORT:MATRIX_SELECTORS -->
| board-name | DISPLAY_DRIVER | TOUCH_DRIVER |
| --- | --- | --- |
| esp32s2-photoframe-it8951 | — | — |
<!-- END COMPILE_FLAG_REPORT:MATRIX_SELECTORS -->

## Usage Map (preprocessor only, generated)

<!-- BEGIN COMPILE_FLAG_REPORT:USAGE -->
- **HAS_BACKLIGHT**
  - src/app/app.ino
  - src/app/board_config.h
  - src/app/display_manager.cpp
  - src/app/drivers/arduino_gfx_driver.cpp
  - src/app/drivers/tft_espi_driver.cpp
- **HAS_BUILTIN_LED**
  - src/app/app.ino
  - src/app/board_config.h
- **HAS_BUTTON**
  - src/app/app.ino
- **HAS_DISPLAY**
  - src/app/app.ino
  - src/app/board_config.h
  - src/app/config_manager.cpp
  - src/app/config_manager.h
  - src/app/display_drivers.cpp
  - src/app/display_manager.cpp
  - src/app/image_api.cpp
  - src/app/lvgl_jpeg_decoder.cpp
  - src/app/lvgl_jpeg_decoder.h
  - src/app/screen_saver_manager.cpp
  - src/app/screen_saver_manager.h
  - src/app/screens.cpp
  - src/app/screens/lvgl_image_screen.cpp
  - src/app/screens/lvgl_image_screen.h
  - src/app/touch_manager.cpp
  - src/app/web_portal.cpp
- **HAS_IMAGE_API**
  - src/app/app.ino
  - src/app/board_config.h
  - src/app/display_manager.cpp
  - src/app/display_manager.h
  - src/app/image_api.cpp
  - src/app/image_api.h
  - src/app/jpeg_preflight.cpp
  - src/app/jpeg_preflight.h
  - src/app/lv_conf.h
  - src/app/lvgl_jpeg_decoder.cpp
  - src/app/lvgl_jpeg_decoder.h
  - src/app/screens.cpp
  - src/app/screens/direct_image_screen.cpp
  - src/app/screens/direct_image_screen.h
  - src/app/screens/lvgl_image_screen.cpp
  - src/app/screens/lvgl_image_screen.h
  - src/app/strip_decoder.cpp
  - src/app/strip_decoder.h
  - src/app/web_portal.cpp
  - src/app/web_portal.h
- **HAS_MQTT**
  - src/app/app.ino
  - src/app/board_config.h
  - src/app/config_manager.cpp
  - src/app/ha_discovery.cpp
  - src/app/ha_discovery.h
  - src/app/mqtt_manager.cpp
  - src/app/mqtt_manager.h
- **HAS_SD_CARD**
  - src/app/app.ino
  - src/app/eink_it8951_renderer.cpp
  - src/app/photoframe_sd.cpp
- **HAS_TOUCH**
  - src/app/app.ino
  - src/app/board_config.h
  - src/app/config_manager.cpp
  - src/app/screen_saver_manager.cpp
  - src/app/touch_drivers.cpp
  - src/app/touch_manager.cpp
  - src/app/touch_manager.h
- **DISPLAY_DRIVER**
  - src/app/board_config.h
  - src/app/display_drivers.cpp
  - src/app/display_manager.cpp
- **TOUCH_DRIVER**
  - src/app/board_config.h
  - src/app/touch_drivers.cpp
  - src/app/touch_manager.cpp
- **EINK_IT8951_TIMING**
  - src/app/eink_it8951_renderer.cpp
- **IMAGE_API_DECODE_HEADROOM_BYTES**
  - src/app/board_config.h
- **IMAGE_API_DEFAULT_TIMEOUT_MS**
  - src/app/board_config.h
- **IMAGE_API_MAX_SIZE_BYTES**
  - src/app/board_config.h
- **IMAGE_API_MAX_TIMEOUT_MS**
  - src/app/board_config.h
- **IMAGE_STRIP_BATCH_MAX_ROWS**
  - src/app/board_config.h
- **LED_ACTIVE_HIGH**
  - src/app/board_config.h
- **LED_PIN**
  - src/app/board_config.h
- **LVGL_BUFFER_PREFER_INTERNAL**
  - src/app/board_config.h
- **LVGL_BUFFER_SIZE**
  - src/app/board_config.h
- **LVGL_TICK_PERIOD_MS**
  - src/app/board_config.h
- **PROJECT_DISPLAY_NAME**
  - src/app/board_config.h
- **SD_POWER_EN_ACTIVE_HIGH**
  - src/app/photoframe_sd.cpp
- **SD_POWER_EN_PIN**
  - src/app/photoframe_sd.cpp
- **TFT_BACKLIGHT_PWM_CHANNEL**
  - src/app/board_config.h
- **WIFI_MAX_ATTEMPTS**
  - src/app/board_config.h
<!-- END COMPILE_FLAG_REPORT:USAGE -->
