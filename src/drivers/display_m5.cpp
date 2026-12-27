#include "display_m5.h"
#include "../core/settings.h"

void DisplayM5::begin() {
    auto& lcd = M5Cardputer.Display;
    lcd.setRotation(1);  // 240x135 landscape
    w_ = lcd.width();
    h_ = lcd.height();

    canvas_.setColorDepth(16);
    useSprite_ = canvas_.createSprite(w_, h_) != nullptr;
    gfx_ = useSprite_ ? static_cast<LovyanGFX*>(&canvas_) : static_cast<LovyanGFX*>(&lcd);
    gfx_->setTextDatum(textdatum_t::top_left);
    gfx_->setTextWrap(false);
}

void DisplayM5::sleepPanel() {
    M5Cardputer.Display.sleep();    // panel sleep + backlight 0 (brightness kept)
}

void DisplayM5::wakePanel() {
    M5Cardputer.Display.wakeup();   // restores the pre-sleep brightness
}

void DisplayM5::setBrightnessPct(uint8_t pct) {
    if (pct > 100) pct = 100;
    M5Cardputer.Display.setBrightness(static_cast<uint8_t>(pct * 255u / 100u));
}

void DisplayM5::setLanguage(Language language) {
    // efontJA includes the accented Latin glyphs missing from efontCN/TW.
    switch (language) {
        case Language::Simplified:  gfx_->setFont(&fonts::efontCN_12); break;
        case Language::Traditional: gfx_->setFont(&fonts::efontTW_12); break;
        default:                    gfx_->setFont(&fonts::efontJA_12); break;
    }
}

void DisplayM5::clear(uint16_t rgb565) {
    gfx_->fillScreen(rgb565);
}

void DisplayM5::fillRect(int x, int y, int w, int h, uint16_t c) {
    gfx_->fillRect(x, y, w, h, c);
}

void DisplayM5::drawText(int x, int y, const char* s, uint16_t c, uint8_t size) {
    gfx_->setTextSize(size);
    gfx_->setTextColor(c);
    gfx_->drawString(s, x, y);
}

void DisplayM5::flush() {
    if (useSprite_) canvas_.pushSprite(&M5Cardputer.Display, 0, 0);
    // Direct-draw fallback: nothing to push.
}
