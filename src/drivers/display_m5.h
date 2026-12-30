#pragma once
#include "../hal/i_display.h"

#include <M5Cardputer.h>

// M5GFX adapter: full-screen sprite (240x135x2 ~ 63KB) with automatic
// fallback to direct panel drawing if the allocation fails (no PSRAM).
class DisplayM5 : public IDisplay {
public:
    void begin();
    bool setFlipped(bool flipped);  // true if the UI needs repainting

    // Panel sleep + backlight off (power saving); wakePanel() restores both.
    // Not part of IDisplay: it is a power policy, not a drawing primitive.
    void sleepPanel();
    void wakePanel();

    // Backlight level in percent (20..100 from settings). The value sticks
    // across sleepPanel()/wakePanel() cycles.
    void setBrightnessPct(uint8_t pct);

    int  width() const override { return w_; }
    int  height() const override { return h_; }
    void setLanguage(Language language) override;
    void clear(uint16_t rgb565) override;
    void fillRect(int x, int y, int w, int h, uint16_t c) override;
    void drawText(int x, int y, const char* s, uint16_t c, uint8_t size) override;
    void flush() override;

private:
    // No parent captured here: DisplayM5 is a global, and reading
    // M5Cardputer.Display during static init races the M5Cardputer global's
    // own construction (undefined TU order) — the sprite would latch a NULL
    // parent and pushSprite() would crash. flush() names the target instead.
    M5Canvas    canvas_;
    LovyanGFX*  gfx_ = nullptr;
    bool        useSprite_ = false;
    bool        flipped_ = false;
    int         w_ = 240, h_ = 135;
};
