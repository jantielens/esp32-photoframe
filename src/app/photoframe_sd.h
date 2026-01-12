#pragma once

#include <stddef.h>
#include <stdbool.h>

// Initializes SD card SPI + mounts SD.
// Returns true on success.
bool photoframe_sd_init();

// Picks a random .bmp file from the SD root directory.
// On success, writes a leading-slash path (e.g. "/image.bmp") into out_path.
// Returns true if a BMP was found.
bool photoframe_sd_pick_random_bmp(char *out_path, size_t out_path_len);
