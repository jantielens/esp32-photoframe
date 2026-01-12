# IT8951 e‑ink performance notes (ESP32‑S2 + Waveshare 7.8" 1872×1404)

This document captures measured performance, what we changed, what helped, and the most likely next steps to improve render time on the **LilyGO ESP32‑S2 v1.1 + Waveshare IT8951 (ED078KC2, 1872×1404)** target.

## TL;DR

- End-to-end “render BMP → refresh → hibernate” is currently **~11.8–12.0s**.
- Time is dominated by **IT8951 image upload (`writeNative`) ~7.2s** and **driver init ~1.3s**.
- SD read (~2.0s) is significant but not the primary limiter.
- Pixel decode/rotation is small (~0.45s) and not worth optimizing further.
- Increasing tile height reduced the number of `writeNative()` calls (176 → 88) but **did not reduce write time**, indicating the bottleneck is **throughput in the IT8951 driver’s SPI transfer implementation**, not per-call overhead.

## Hardware / constraints

- Board: ESP32‑S2 (no embedded PSRAM)
- Display: Waveshare IT8951 driver HAT + 7.8" panel 1872×1404
- Format: 8bpp grayscale upload to IT8951
- Storage: SD card

Note: The ESP32‑S2 in this setup reports **no PSRAM**, so “move buffers to PSRAM” is not an option on this hardware.

## Where the renderer lives

- Renderer: [src/app/eink_it8951_renderer.cpp](../src/app/eink_it8951_renderer.cpp)
- Driver used: `GxEPD2_it78_1872x1404` (GxEPD2 IT8951 backend)

The renderer contains instrumentation prints with timing per stage.

## Baseline timing breakdown (measured)

Representative run (full-screen BMP render):

- `init`: ~1305 ms
- `writeScreenBuffer`: skipped when full-screen (previously ~3832 ms)
- SD read: ~1980–2000 ms
- decode: ~440–470 ms
- `writeNative` upload (8bpp payload): ~7180–7330 ms
- `refresh`: ~627 ms
- `hibernate`: ~201 ms
- **total**: ~11.8–12.0 s

### Rotation cost

Rotation (180°) was tested on/off. Decode time differed by ~20 ms and total by ~160 ms, with most of that delta showing up in the write stage.

Conclusion: rotation overhead is **negligible** relative to the upload time.

## What helped (implemented)

### 1) Avoid per-row `seek()` on SD

BMP reading was changed from “seek per row” to “seek once to imageOffset and read sequential rows”, skipping row padding via `file.seek(file.position() + skip)`.

Why it matters:
- Random seeks on SD are expensive.
- Sequential reads are typically much faster and more consistent.

### 2) Skip `writeScreenBuffer()` for full-screen renders

When the image fully covers the display, clearing the entire IT8951 buffer to white is wasted work.

Measured improvement:
- `writeScreenBuffer` previously cost ~3.8s and is now skipped for full-screen renders.

### 3) Tile uploads (batch multiple rows per `writeNative()`)

The renderer batches rows into a “tile buffer” and calls `writeNative()` once per tile.

- `EINK_TILE_ROWS` is now a compile-time setting (default currently 16).

Observed:
- Tile writes count dropped from 176 (8 rows) to 88 (16 rows).
- **Upload time (`write`) stayed ~7.2s**, meaning the current limiting factor is not per-call overhead.

## What did *not* help much

### Increasing tile height (8 → 16 rows)

This should reduce overhead if the overhead is dominated by per-call setup. Instead, `write` time stayed essentially constant.

Interpretation:
- The IT8951 driver’s bulk transfer path is likely dominated by **byte/word-level API overhead** (e.g., lots of `SPI.transfer()` calls) rather than command overhead.
- The total payload is ~2.63MB per full-screen image, so the transfer implementation matters a lot.

## Likely root cause of the ~7.2s upload

The upstream IT8951 driver implementation uses many `SPI.transfer()` calls (per 16-bit word) inside loops.

Why this is slow:
- `SPI.transfer()` call overhead is high compared to a DMA/bulk transfer.
- Full-screen 8bpp upload is on the order of millions of bytes, so per-byte/per-word overhead dominates.

Sanity check:
- SPI clock in the driver is set to **24 MHz** in `SPISettings` (as implemented upstream).
- Idealized throughput at 24 MHz for 2.63MB is on the order of ~1 second.
- Seeing ~7 seconds implies we are far from the SPI bus limit and are likely limited by software overhead in the transfer loop.

## Next steps (recommended order)

### Step 1: Confirm current SPI clock and stability headroom

Goal: see if the system can tolerate higher than 24 MHz.

- If the IT8951 HAT + wiring supports it, increasing to 30–40 MHz may help.
- Risks: signal integrity issues (especially with long wires), intermittent corruption.

How:
- This depends on the driver API: ideally expose an override for SPISettings.
- If the library hardcodes 24 MHz, this requires driver changes.

### Step 2 (high impact): Implement bulk SPI writes in the IT8951 driver

Goal: reduce per-word overhead by using `SPI.writeBytes()` / `transferBytes()` (or an ESP-IDF SPI DMA path) instead of calling `SPI.transfer()` for every byte.

Expected impact:
- This is the most likely way to reduce upload time from ~7.2s toward the “bus-speed” envelope.

Important repository rule:
- **Do not modify files under `~/Arduino/libraries`** (or any global Arduino installation paths).
- If driver modifications are needed, **vendor** the driver into this repo.

Suggested approach (vendoring):
- Vendor only the required IT8951 driver source files (and minimal dependent headers) into the repo under a driver-scoped vendor directory.
- Patch the vendored IT8951 driver:
  - Replace `_writeData16(const uint16_t* d, uint32_t n)` loops with a chunked conversion to big-endian bytes and call `SPI.writeBytes()`.
  - Keep a small static conversion buffer (e.g., 4KB) to avoid heap overhead.

Validation:
- Re-run the existing timing logs; the primary metric is `write` time.

### Step 3: Consider a different upload strategy

If bulk `writeBytes()` isn’t enough:
- Use ESP-IDF SPI master transactions (DMA) directly.
- If the IT8951 protocol requires specific preambles per chunk, ensure the driver batches correctly while keeping CS asserted.

### Step 4: Reduce SD read time (secondary)

Current SD read is ~2s. After driver optimization, SD may become the next bottleneck.

Options:
- Ensure SD bus uses high clock and efficient SPI settings.
- Use larger read buffers (already ~2.6MB sequentially is good).
- Consider storing images in a format that is cheaper to decode/stream (but decode is already small).

## Current instrumentation

The renderer prints:
- init time
- writeScreenBuffer time (or “skipped”)
- aggregate SD read / decode / write time
- number of tile writes and tile_rows
- refresh time
- hibernate time
- total time

These logs are intentionally structured so we can compare results after each optimization.

## Notes on memory work (portal mode)

Earlier work reduced portal-mode RAM pressure by:
- allocating BMP decode buffers only during rendering
- moving the IT8951 display object to on-demand allocation instead of global static storage

However, this board reports no PSRAM, so PSRAM optimizations are not applicable here.
