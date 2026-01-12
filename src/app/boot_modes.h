#pragma once

#include <Arduino.h>

// Keep small types in a header so Arduino's auto-prototype generation
// can see them before it injects function prototypes for app.ino.

enum class RunMode : uint8_t {
  Portal = 0,
  PhotoframeSd,
  PhotoframeNetFetch, // reserved for future: fetch image over WiFi (no portal)
};

enum class KeyBootAction : uint8_t {
  None = 0,
  Click,
  Hold,
};
