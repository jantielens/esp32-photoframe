#pragma once

// Board: Lilygo ESP32-S2 v1.1
// Display: Waveshare 1872x1404 7.8" E-Ink with IT8951 controller
//
// Phase-1 (POC) goals:
// - Keep the WiFi/web portal code available for configuration
// - Get the quick&dirty /sample behavior working in the template project
//
// Pin mapping is currently assumed to match /sample/theframe.ino.

// Keep template display/LVGL disabled for Phase-1.
// Enable display + LVGL UI support.
#define HAS_DISPLAY false
// Enable touch input support.
#define HAS_TOUCH false

// Keep MQTT disabled for Phase-1 POC (can be re-enabled later if needed)
// Enable MQTT and Home Assistant integration.
#define HAS_MQTT false

// Disable Image API for now
// Enable Image API endpoints (JPEG upload/download/display).
#define HAS_IMAGE_API false

// On-board buttons:
// - IO0 is BOOT/strap
// - GPIO21 is the user/KEY button (S3 in LilyGO schematic)
// Enable user/KEY button input.
#define HAS_BUTTON true
// GPIO pin for the user/KEY button.
#define BUTTON_PIN 21

// --- Photoframe / SD card ---
// Enable SD card support.
#define HAS_SD_CARD true

// SD Card (SPI)
// SD card SPI chip select pin.
#define SD_CS_PIN 10
// SD card SPI MOSI pin.
#define SD_MOSI_PIN 11
// SD card SPI SCK pin.
#define SD_SCK_PIN 12
// SD card SPI MISO pin.
#define SD_MISO_PIN 13

// Optional power enable for SD card (as used in /sample)
// SD card power enable pin.
#define SD_POWER_EN_PIN 14
// SD power enable polarity: true if HIGH powers the SD card.
#define SD_POWER_EN_ACTIVE_HIGH true

// --- IT8951 display (SPI-like interface via GxIT8951) ---
// IT8951 chip select pin.
#define IT8951_CS_PIN SS
// IT8951 D/C (data/command) pin.
#define IT8951_DC_PIN 37
// IT8951 reset pin.
#define IT8951_RST_PIN 38
// IT8951 busy pin (panel controller busy signal).
#define IT8951_BUSY_PIN 4

// VCOM value used by /sample
// IT8951 VCOM setting.
#define IT8951_VCOM 1553

// Enable detailed timing logs from the IT8951 renderer.
// Enable detailed renderer timing logs for IT8951.
#define EINK_IT8951_TIMING 1

// Phase-1 deep sleep duration
// Photoframe deep sleep duration (seconds).
#define PHOTOFRAME_SLEEP_SECONDS 60
