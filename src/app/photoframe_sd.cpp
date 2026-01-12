#include "photoframe_sd.h"

#include "board_config.h"

#if HAS_SD_CARD

#include <Arduino.h>
#include <FS.h>
#include <SD.h>
#include <SPI.h>

static SPIClass sd_spi(HSPI);

static bool has_bmp_extension(const char *name) {
    if (!name) return false;
    size_t len = strlen(name);
    if (len < 4) return false;
    const char *ext = name + (len - 4);
    return (strcasecmp(ext, ".bmp") == 0);
}

static int count_bmp_files(File &dir) {
    int count = 0;
    File file = dir.openNextFile();
    while (file) {
        if (!file.isDirectory()) {
            if (has_bmp_extension(file.name())) {
                count++;
            }
        }
        file.close();
        file = dir.openNextFile();
    }
    return count;
}

bool photoframe_sd_init() {
    #ifdef SD_POWER_EN_PIN
    pinMode(SD_POWER_EN_PIN, OUTPUT);
    #if SD_POWER_EN_ACTIVE_HIGH
    digitalWrite(SD_POWER_EN_PIN, HIGH);
    #else
    digitalWrite(SD_POWER_EN_PIN, LOW);
    #endif
    delay(10);
    #endif

    // Keep SD on its own SPI peripheral so we don't reconfigure the global
    // SPI pins used by the IT8951 driver.
    sd_spi.begin(SD_SCK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);

    // The sample used 80MHz SPI; keep it for parity.
    if (!SD.begin(SD_CS_PIN, sd_spi, 80000000)) {
        Serial.println("SD: Card Mount Failed");
        return false;
    }

    Serial.println("SD: init ok");
    return true;
}

bool photoframe_sd_pick_random_bmp(char *out_path, size_t out_path_len) {
    if (!out_path || out_path_len == 0) return false;
    out_path[0] = '\0';

    File root = SD.open("/");
    if (!root || !root.isDirectory()) {
        Serial.println("SD: Failed to open root dir");
        return false;
    }

    int total = count_bmp_files(root);
    root.close();

    if (total <= 0) {
        Serial.println("SD: No .bmp files found");
        return false;
    }

    // Pick index uniformly.
    uint32_t r = esp_random();
    int target = (int)(r % (uint32_t)total);

    root = SD.open("/");
    if (!root || !root.isDirectory()) {
        Serial.println("SD: Failed to reopen root dir");
        return false;
    }

    File file = root.openNextFile();
    int idx = 0;
    while (file) {
        if (!file.isDirectory() && has_bmp_extension(file.name())) {
            if (idx == target) {
                // Ensure leading slash.
                const char *name = file.name();
                if (name[0] == '/') {
                    strlcpy(out_path, name, out_path_len);
                } else {
                    snprintf(out_path, out_path_len, "/%s", name);
                }
                file.close();
                root.close();
                return true;
            }
            idx++;
        }
        file.close();
        file = root.openNextFile();
    }

    root.close();
    Serial.println("SD: Failed to select bmp (unexpected)");
    return false;
}

#else

bool photoframe_sd_init() { return false; }
bool photoframe_sd_pick_random_bmp(char *out_path, size_t out_path_len) {
    (void)out_path;
    (void)out_path_len;
    return false;
}

#endif
