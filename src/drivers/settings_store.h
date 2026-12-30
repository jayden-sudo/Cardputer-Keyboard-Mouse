#pragma once
#include "../hal/i_settings_store.h"

// SD-first settings persistence with NVS fallback (guide §10):
//   SD present  -> /kbmouse/settings.txt (user-editable text)
//   SD missing  -> Preferences namespace "kbm", blob key "cfg"
// Never calls nvs_flash_erase (Launcher constraint).
class SettingsStore : public ISettingsStore {
public:
    void begin();  // probes the SD card once at startup

    bool load(Settings& s) override;
    bool save(const Settings& s) override;
    bool saveFavorite(const char* path);
    bool readFavorite(char* path, size_t size);
    const char* backendName() const override { return sdOk_ ? "SD" : "NVS"; }

private:
    bool sdOk_ = false;
};
