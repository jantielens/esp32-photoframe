#pragma once

#include <stdbool.h>

// Render a BMP from SD to the IT8951 e-ink display.
// The path should be an absolute SD path like "/photo.bmp".
// Returns true on success.
bool eink_it8951_render_bmp_from_sd(const char *path);
