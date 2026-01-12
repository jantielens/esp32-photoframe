# ESP32 Photoframe

An ESP32-based photoframe that picks a random BMP from an SD card, renders it to a Waveshare IT8951 e-ink panel (8bpp grayscale), then deep-sleeps.

## Hardware target (v1)

- LilyGO ESP32-S2 v1.1
- Waveshare IT8951 + 7.8" panel ED078KC2 (1872×1404)

## What it does

- Photoframe: mount SD → pick a random `.bmp` from the SD root (`/`) → render → deep sleep.
- Portal: WiFi/captive portal remains available for configuration/debug (depending on boot path and configuration).

## Getting started

### 1) Setup toolchain (first time)

```bash
./setup.sh
```

### 2) Build

```bash
./build.sh esp32s2-photoframe-it8951
```

### 3) Upload

```bash
./upload.sh esp32s2-photoframe-it8951
```

### 4) Monitor

```bash
./monitor.sh
```

## SD card

- Place one or more `.bmp` files in the SD card root directory (`/`).
- Filenames are matched case-insensitively.

## Configuration

- Project-level overrides: `config.project.sh` (optional)
- Board overrides: `src/boards/esp32s2-photoframe-it8951/board_overrides.h`

## Debug / profiling

IT8951 renderer timing logs are controlled by `EINK_IT8951_TIMING` (enabled for the target board via board overrides).
