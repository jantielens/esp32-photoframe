#include "eink_it8951_renderer.h"

#include "board_config.h"

#if HAS_SD_CARD

#include <Arduino.h>
#include <FS.h>
#include <SD.h>

#include <esp_heap_caps.h>
#include <soc/soc_caps.h>
#include <new>
#include <esp_timer.h>

// Set to 1 (e.g., in board_overrides.h) to enable detailed timing logs.
#ifndef EINK_IT8951_TIMING
#define EINK_IT8951_TIMING 0
#endif

#if EINK_IT8951_TIMING
#define EINK_TIMING_PRINTF(...) do { Serial.printf(__VA_ARGS__); } while (0)
#define EINK_TIMING_PRINTLN(msg) do { Serial.println(msg); } while (0)
#else
#define EINK_TIMING_PRINTF(...) do { } while (0)
#define EINK_TIMING_PRINTLN(msg) do { } while (0)
#endif

// Use GxEPD2's IT8951 driver for ED078KC2 (1872x1404).
// Include a top-level GxEPD2 header first so the Arduino build system
// resolves and adds the GxEPD2 include path.
#include <GxEPD2_BW.h>
#include <it8951/GxEPD2_it78_1872x1404.h>

// Diagnostics (Serial maps to USBSerial on ESP32-S2 when CDC-on-boot is enabled)

// IT8951 wiring (from board overrides)
// NOTE: We allocate the display object on-demand (prefer PSRAM) so portal mode
// doesn't permanently consume internal RAM for a driver that isn't used there.
struct It8951DisplayHandle {
    GxEPD2_it78_1872x1404 *display = nullptr;
    void *block = nullptr;
    bool block_is_caps = false;
};

static bool alloc_it8951_display(It8951DisplayHandle &h)
{
    void *mem = nullptr;

#if SOC_SPIRAM_SUPPORTED
    if (psramFound()) {
        mem = heap_caps_malloc(sizeof(GxEPD2_it78_1872x1404), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (mem) h.block_is_caps = true;
    }
#endif

    if (!mem) {
        mem = heap_caps_malloc(sizeof(GxEPD2_it78_1872x1404), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
        if (mem) h.block_is_caps = true;
    }

    if (!mem) {
        mem = malloc(sizeof(GxEPD2_it78_1872x1404));
        h.block_is_caps = false;
    }

    if (!mem) return false;

    h.block = mem;
    h.display = new (mem) GxEPD2_it78_1872x1404(IT8951_CS_PIN, IT8951_DC_PIN, IT8951_RST_PIN, IT8951_BUSY_PIN);
    return true;
}

static void free_it8951_display(It8951DisplayHandle &h)
{
    if (h.display) {
        h.display->~GxEPD2_it78_1872x1404();
        h.display = nullptr;
    }

    if (h.block) {
        if (h.block_is_caps) heap_caps_free(h.block);
        else free(h.block);
        h.block = nullptr;
    }

    h = {};
}

// --- BMP helpers (ported + cleaned up from /sample) ---

static uint16_t read16(File &f) {
    uint16_t result;
    ((uint8_t *)&result)[0] = f.read();
    ((uint8_t *)&result)[1] = f.read();
    return result;
}

static uint32_t read32(File &f) {
    uint32_t result;
    ((uint8_t *)&result)[0] = f.read();
    ((uint8_t *)&result)[1] = f.read();
    ((uint8_t *)&result)[2] = f.read();
    ((uint8_t *)&result)[3] = f.read();
    return result;
}

static const uint16_t input_buffer_pixels = 1872;
static const uint16_t max_row_width = 1872;
static const uint16_t max_palette_pixels = 256;

// How many rows to batch per IT8951 writeNative() call.
// Larger = fewer transactions (faster) but more internal/DMA buffer memory.
#ifndef EINK_TILE_ROWS
#define EINK_TILE_ROWS 16
#endif
static const uint8_t tile_rows = EINK_TILE_ROWS;

struct BmpDecodeBuffers {
    uint8_t *input_buffer = nullptr;      // 3 * max_row_width bytes (24bpp) (prefer PSRAM)
    uint8_t *output_row_grey = nullptr;   // max_row_width bytes (prefer internal/DMA)
    uint8_t *grey_palette = nullptr;      // 256 bytes (prefer PSRAM)

    void *input_palette_block = nullptr;
    bool input_palette_is_caps = false;
    void *row_block = nullptr;
    bool row_is_caps = false;
};

static bool alloc_bmp_decode_buffers(BmpDecodeBuffers &b)
{
    // Allocate separate blocks so we can put the largest buffers in PSRAM,
    // but keep the row buffer in internal (DMA-capable) RAM for SPI.
    const size_t input_bytes = (size_t)(3U * input_buffer_pixels);
    const size_t palette_bytes = (size_t)max_palette_pixels;
    const size_t row_bytes = (size_t)max_row_width * (size_t)tile_rows;

    const size_t input_palette_total = input_bytes + palette_bytes;

    // 1) Prefer PSRAM for the SD read buffer + palette.
    void *ip = nullptr;
#if SOC_SPIRAM_SUPPORTED
    if (psramFound()) {
        ip = heap_caps_malloc(input_palette_total, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (ip) b.input_palette_is_caps = true;
    }
#endif
    if (!ip) {
        ip = heap_caps_malloc(input_palette_total, MALLOC_CAP_8BIT);
        if (ip) b.input_palette_is_caps = true;
    }
    if (!ip) {
        ip = malloc(input_palette_total);
        b.input_palette_is_caps = false;
    }
    if (!ip) return false;

    // 2) Prefer internal + DMA for the row buffer that is passed to writeNative().
    void *row = heap_caps_malloc(row_bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT | MALLOC_CAP_DMA);
    if (row) b.row_is_caps = true;
    if (!row) {
        row = heap_caps_malloc(row_bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
        if (row) b.row_is_caps = true;
    }
    if (!row) {
        row = malloc(row_bytes);
        b.row_is_caps = false;
    }
    if (!row) {
        if (b.input_palette_is_caps) heap_caps_free(ip);
        else free(ip);
        return false;
    }

    b.input_palette_block = ip;
    b.row_block = row;

    uint8_t *ip8 = (uint8_t*)ip;
    b.input_buffer = ip8;
    b.grey_palette = ip8 + input_bytes;
    b.output_row_grey = (uint8_t*)row;
    return true;
}

static void free_bmp_decode_buffers(BmpDecodeBuffers &b)
{
    if (b.input_palette_block) {
        if (b.input_palette_is_caps) heap_caps_free(b.input_palette_block);
        else free(b.input_palette_block);
    }
    if (b.row_block) {
        if (b.row_is_caps) heap_caps_free(b.row_block);
        else free(b.row_block);
    }
    b = {};
}

// Draw BMP at (x,y) in the physical coordinate space.
static bool drawBitmapFromSD_16G(const char *path, int16_t x, int16_t y) {
#if EINK_IT8951_TIMING
    const int64_t t_start_us = esp_timer_get_time();
#endif

    It8951DisplayHandle disp;
    if (!alloc_it8951_display(disp) || !disp.display) {
        Serial.println("EINK: OOM allocating IT8951 driver");
        free_it8951_display(disp);
        return false;
    }

    // Disable GxEPD2 internal diagnostics (it prints IT8951 info that can be
    // confusing/noisy; we use our own Serial logs instead).
    {
    #if EINK_IT8951_TIMING
        const int64_t t0 = esp_timer_get_time();
    #endif
        disp.display->init(0);
    #if EINK_IT8951_TIMING
        const int64_t t1 = esp_timer_get_time();
        EINK_TIMING_PRINTF("EINK: init %lld ms\n", (long long)((t1 - t0) / 1000));
    #endif
    }

    // Fix physical orientation (POC): rotate 180° in software.
    const bool rotate_180 = true;

    BmpDecodeBuffers buffers;
    if (!alloc_bmp_decode_buffers(buffers)) {
        Serial.println("EINK: OOM allocating BMP decode buffers");
        free_it8951_display(disp);
        return false;
    }

    File file = SD.open(path, FILE_READ);
    if (!file) {
        Serial.print("EINK: Failed to open ");
        Serial.println(path);
        free_bmp_decode_buffers(buffers);
        free_it8951_display(disp);
        return false;
    }

    bool valid = false;

    if ((x >= (int16_t)GxEPD2_it78_1872x1404::WIDTH) || (y >= (int16_t)GxEPD2_it78_1872x1404::HEIGHT)) {
        file.close();
        free_bmp_decode_buffers(buffers);
        free_it8951_display(disp);
        return false;
    }

    uint16_t signature = read16(file);
    if (signature != 0x4D42) {
        Serial.println("EINK: Not a BMP");
        file.close();
        free_bmp_decode_buffers(buffers);
        free_it8951_display(disp);
        return false;
    }

    (void)read32(file); // fileSize
    (void)read32(file); // creatorBytes
    uint32_t imageOffset = read32(file);
    (void)read32(file); // headerSize
    uint32_t width = read32(file);
    int32_t height = (int32_t)read32(file);
    uint16_t planes = read16(file);
    uint16_t depth = read16(file);
    uint32_t format = read32(file);

    if ((planes == 1) && ((format == 0) || (format == 3))) {
        // BMP rows are padded (if needed) to 4-byte boundary
        uint32_t rowSize = (width * depth / 8 + 3) & ~3;
        if (depth < 8) rowSize = ((width * depth + 8 - depth) / 8 + 3) & ~3;

        const bool bmp_top_down = (height < 0);
        if (height < 0) height = -height;

        uint16_t w = (uint16_t)width;
        uint16_t h = (uint16_t)height;

        if ((x + w - 1) >= GxEPD2_it78_1872x1404::WIDTH) w = GxEPD2_it78_1872x1404::WIDTH - x;
        if ((y + h - 1) >= GxEPD2_it78_1872x1404::HEIGHT) h = GxEPD2_it78_1872x1404::HEIGHT - y;

        // IT8951 expects x and w to be multiples of 8.
        w = (uint16_t)(w & ~0x7);
        if (w == 0) {
            file.close();
            free_bmp_decode_buffers(buffers);
            free_it8951_display(disp);
            return false;
        }

        if (w <= max_row_width) {
            valid = true;

            uint8_t bitmask = 0xFF;
            uint8_t bitshift = 8 - depth;
            if (depth <= 8) {
                if (depth < 8) bitmask >>= depth;

                // Palette is located just before imageOffset.
                file.seek(imageOffset - (4 << depth));

                for (uint16_t pn = 0; pn < (1U << depth); pn++) {
                    // palette entry: B, G, R, 0
                    uint8_t blue = file.read();
                    uint8_t green = file.read();
                    uint8_t red = file.read();
                    (void)file.read();

                    // Convert to mono + 16 gray mapping (match sample behavior)
                    uint8_t grey = (uint8_t)((red + green + blue) / 3);
                    if (pn < max_palette_pixels) {
                        buffers.grey_palette[pn] = grey;
                    }
                }
            }

            // Prepare controller memory (screen refresh happens at the end).
            // If we fully cover the display, skip the full-screen clear to save time.
            const bool covers_full_screen =
                (x == 0) && (y == 0) &&
                (w == (uint16_t)GxEPD2_it78_1872x1404::WIDTH) &&
                (h == (uint16_t)GxEPD2_it78_1872x1404::HEIGHT);

            if (!covers_full_screen) {
#if EINK_IT8951_TIMING
                const int64_t t0 = esp_timer_get_time();
#endif
                disp.display->writeScreenBuffer(0xFF); // 0xFF = white for IT8951 8bpp buffer
#if EINK_IT8951_TIMING
                const int64_t t1 = esp_timer_get_time();
                EINK_TIMING_PRINTF("EINK: writeScreenBuffer %lld ms\n", (long long)((t1 - t0) / 1000));
#endif
            } else {
                EINK_TIMING_PRINTLN("EINK: writeScreenBuffer skipped (full-screen render)");
            }

            // Jump to pixel data once; then read rows sequentially.
            file.seek(imageOffset);

            int64_t read_us = 0;
            int64_t decode_us = 0;
            int64_t write_us = 0;
            uint32_t rows_written = 0;
            uint32_t bytes_read = 0;

            // Determine if Y targets increase or decrease with sequential file rows.
            // This affects how we lay out rows in the tile buffer.
            auto y_target_for_row = [&](uint16_t r) -> int16_t {
                const uint16_t logical_row = bmp_top_down ? r : (uint16_t)(h - 1 - r);
                const int16_t y_phys = (int16_t)(y + (int16_t)logical_row);
                return rotate_180
                    ? (int16_t)(GxEPD2_it78_1872x1404::HEIGHT - 1 - y_phys)
                    : y_phys;
            };

            int64_t tile_write_us = 0;
            uint32_t tile_writes = 0;

            uint16_t tile_fill = 0;
            int16_t tile_y_first = 0;
            bool tile_descending = false;

            for (uint16_t row = 0; row < h; row++) {
                // Read only the bytes needed for the visible width `w`.
                uint32_t needed = 0;
                if (depth == 24) needed = (uint32_t)w * 3U;
                else if (depth == 16) needed = (uint32_t)w * 2U;
                else if (depth <= 8) needed = (uint32_t)(((uint32_t)w * (uint32_t)depth + 7U) / 8U);
                else {
                    valid = false;
                    break;
                }

                const size_t input_capacity = (size_t)(3U * input_buffer_pixels);
                if (needed > input_capacity) {
                    valid = false;
                    break;
                }

#if EINK_IT8951_TIMING
                const int64_t t_read0 = esp_timer_get_time();
#endif
                uint32_t got = file.read(buffers.input_buffer, needed);
#if EINK_IT8951_TIMING
                // Note: file.read() timing includes SD + FS overhead.
                const int64_t t_read1 = esp_timer_get_time();
                read_us += (t_read1 - t_read0);
                bytes_read += got;
#endif

                if (got != needed) {
                    valid = false;
                    break;
                }

                // Skip the remainder of the BMP row (cropped pixels + padding) without reading.
                if (rowSize > needed) {
                    const uint32_t skip = rowSize - needed;
                    file.seek(file.position() + skip);
                }

                if (tile_fill == 0) {
                    tile_y_first = y_target_for_row(row);
                    if (row + 1 < h) {
                        const int16_t y1 = y_target_for_row((uint16_t)(row + 1));
                        tile_descending = (y1 < tile_y_first);
                    } else {
                        tile_descending = false;
                    }
                }

#if EINK_IT8951_TIMING
                const int64_t t_dec0 = esp_timer_get_time();
#endif

                uint32_t in_idx = 0;
                uint8_t in_byte = 0;
                uint8_t in_bits = 0;

                // Pick row destination inside the tile buffer.
                // For descending Y, fill from the end so we can write a contiguous block later.
                uint16_t tile_index = tile_descending
                    ? (uint16_t)((tile_rows - 1) - tile_fill)
                    : tile_fill;
                uint8_t *dst_row = buffers.output_row_grey + (size_t)tile_index * (size_t)max_row_width;

                uint8_t *outp = rotate_180 ? (dst_row + (w - 1)) : dst_row;
                const int out_step = rotate_180 ? -1 : 1;

                for (uint16_t col = 0; col < w; col++) {
                    uint32_t pixel = 0;

                    if (depth == 24) {
                        // B, G, R
                        uint8_t b = buffers.input_buffer[in_idx++];
                        uint8_t g = buffers.input_buffer[in_idx++];
                        uint8_t r = buffers.input_buffer[in_idx++];
                        pixel = (uint8_t)((r + g + b) / 3);
                    } else if (depth == 16) {
                        // 565
                        uint16_t p = (uint16_t)(buffers.input_buffer[in_idx] | (buffers.input_buffer[in_idx + 1] << 8));
                        in_idx += 2;
                        uint8_t r = (uint8_t)(((p >> 11) & 0x1F) * 255 / 31);
                        uint8_t g = (uint8_t)(((p >> 5) & 0x3F) * 255 / 63);
                        uint8_t b = (uint8_t)((p & 0x1F) * 255 / 31);
                        pixel = (uint8_t)((r + g + b) / 3);
                    } else if (depth <= 8) {
                        if (in_bits == 0) {
                            in_byte = buffers.input_buffer[in_idx++];
                            in_bits = 8;
                        }
                        in_bits -= depth;
                        uint8_t pn = (uint8_t)((in_byte >> in_bits) & bitmask);
                        pixel = buffers.grey_palette[pn];
                    } else {
                        // Unsupported bit depth
                        valid = false;
                        break;
                    }

                    // 8bpp grayscale (0=black, 255=white)
                    *outp = (uint8_t)pixel;
                    outp += out_step;
                }

#if EINK_IT8951_TIMING
                const int64_t t_dec1 = esp_timer_get_time();
                decode_us += (t_dec1 - t_dec0);
#endif

                if (!valid) break;

                tile_fill++;
                rows_written++;

                // Flush tile when full or at the end.
                if (tile_fill == tile_rows || row + 1 == h) {
                    // Note: IT8951 expects x and w to be multiples of 8.
                    int16_t x_target = rotate_180 ? (int16_t)(GxEPD2_it78_1872x1404::WIDTH - w - x) : x;

                    int16_t y_start = tile_y_first;
                    uint8_t *tile_ptr = buffers.output_row_grey;
                    if (tile_descending) {
                        // First filled row had the highest y; the contiguous tile starts at y_first-(tile_fill-1).
                        y_start = (int16_t)(tile_y_first - (int16_t)(tile_fill - 1));
                        tile_ptr = buffers.output_row_grey + (size_t)(tile_rows - tile_fill) * (size_t)max_row_width;
                    }

#if EINK_IT8951_TIMING
                    const int64_t t_wr0 = esp_timer_get_time();
#endif
                    disp.display->writeNative(tile_ptr, nullptr, x_target, y_start, w, tile_fill, false, false, false);
#if EINK_IT8951_TIMING
                    const int64_t t_wr1 = esp_timer_get_time();
                    write_us += (t_wr1 - t_wr0);
                    tile_write_us += (t_wr1 - t_wr0);
                    tile_writes++;
#endif

                    tile_fill = 0;
                }
            }

#if EINK_IT8951_TIMING
            EINK_TIMING_PRINTF(
                "EINK: rows=%u bytes=%u read=%lld ms decode=%lld ms write=%lld ms\n",
                (unsigned)rows_written,
                (unsigned)bytes_read,
                (long long)(read_us / 1000),
                (long long)(decode_us / 1000),
                (long long)(write_us / 1000)
            );
            EINK_TIMING_PRINTF(
                "EINK: tile writes=%u tile_write=%lld ms (tile_rows=%u)\n",
                (unsigned)tile_writes,
                (long long)(tile_write_us / 1000),
                (unsigned)tile_rows
            );
#endif
        }
    }

    file.close();

    if (!valid) {
        Serial.println("EINK: BMP render failed");
        free_bmp_decode_buffers(buffers);
        free_it8951_display(disp);
        return false;
    }

    {
    #if EINK_IT8951_TIMING
        const int64_t t0 = esp_timer_get_time();
    #endif
        disp.display->refresh(false);
    #if EINK_IT8951_TIMING
        const int64_t t1 = esp_timer_get_time();
        EINK_TIMING_PRINTF("EINK: refresh %lld ms\n", (long long)((t1 - t0) / 1000));
    #endif
    }

    {
    #if EINK_IT8951_TIMING
        const int64_t t0 = esp_timer_get_time();
    #endif
        disp.display->hibernate();
    #if EINK_IT8951_TIMING
        const int64_t t1 = esp_timer_get_time();
        EINK_TIMING_PRINTF("EINK: hibernate %lld ms\n", (long long)((t1 - t0) / 1000));
    #endif
    }

    free_bmp_decode_buffers(buffers);
    free_it8951_display(disp);

#if EINK_IT8951_TIMING
    const int64_t t_end_us = esp_timer_get_time();
    EINK_TIMING_PRINTF("EINK: total %lld ms\n", (long long)((t_end_us - t_start_us) / 1000));
#endif
    return true;
}

bool eink_it8951_render_bmp_from_sd(const char *path) {
    if (!path || strlen(path) == 0) return false;
    Serial.print("EINK: Rendering ");
    Serial.println(path);
    return drawBitmapFromSD_16G(path, 0, 0);
}

#else

bool eink_it8951_render_bmp_from_sd(const char *path) {
    (void)path;
    return false;
}

#endif
