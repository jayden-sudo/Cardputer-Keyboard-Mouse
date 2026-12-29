#include "status_bar.h"
#include "translations.h"

#include <cstdio>

namespace {
constexpr uint16_t kBg      = 0x0000;  // black
constexpr uint16_t kBarBg   = 0x2124;  // dark grey
constexpr uint16_t kText    = 0xFFFF;  // white
constexpr uint16_t kDim     = 0x8410;  // grey
constexpr uint16_t kGood    = 0x07E0;  // green
constexpr uint16_t kWarn    = 0xFD20;  // orange
constexpr uint16_t kAccent  = 0x07FF;  // cyan
}

void StatusBar::setModel(const Model& m) {
    if (m == model_) return;
    model_ = m;
    dirty_ = true;
}

void StatusBar::draw(IDisplay& d) {
    if (!dirty_) return;
    dirty_ = false;

    const Model& m = model_;
    const auto lang = m.language;
    d.setLanguage(lang);
    d.clear(kBg);
    d.fillRect(0, 0, d.width(), 16, kBarBg);

    char buf[40];

    // Transport + slot + link state.
    if (m.usb) {
        snprintf(buf, sizeof(buf), "USB %s", m.connState == 2 ? "OK" : "--");
    } else {
        const char* st = m.connState == 2 ? "OK" : (m.connState == 1 ? "ADV" : "--");
        snprintf(buf, sizeof(buf), "BLE%u %s", m.slot + 1, st);
    }
    d.drawText(4, 4, buf, m.connState == 2 ? kGood : kWarn, 1);

    // Input mode.
    static const char* kModes[3] = {"[KEY]", "[MOUSE]", "[K+M]"};
    d.drawText(70, 4, kModes[m.mode <= 2 ? m.mode : 2], kAccent, 1);

    // CapsLock (host LED), sensitivity, battery.
    if (m.caps) d.drawText(122, 4, "CAPS", kWarn, 1);
    snprintf(buf, sizeof(buf), "S%u", m.sens);
    d.drawText(158, 4, buf, kText, 1);
    if (m.battery >= 0) {
        snprintf(buf, sizeof(buf), "%3d%%", m.battery);
        d.drawText(206, 4, buf, kText, 1);
    }

    d.drawText(8, 23, ui::modes[m.mode <= 2 ? m.mode : 2](lang), kText, 2);

    if (m.mode != 0) {
        if (m.imuFailed) d.drawText(8, 52, ui::noImu(lang), kWarn, 1);
        if (m.arrowSource) {
            d.drawText(8, 72, m.mode == 1 ? ui::arrowHint(lang) : ui::mouseOnly(lang), kDim, 1);
        } else if (!m.calibrated) {
            d.drawText(8, 52, ui::calibrate(lang), kWarn, 1);
        } else {
            d.drawText(8, 52, m.moveEnabled ? ui::moving(lang) : ui::held(lang), kAccent, 1);
            d.drawText(8, 72, m.mode == 1 ? ui::buttons(lang) : ui::combo(lang), kDim, 1);
        }
    }
    d.drawText(8, 99, ui::controls(lang), kDim, 1);
    if (m.micActive) d.drawText(8, 118, "MIC  USB", kWarn, 1);
    else if (!m.usb && m.connState == 1) {
        d.drawText(8, 118, ui::pair(lang), kDim, 1);
    } else if (m.connState == 2 && m.mode != 1 && (m.voiceAuto || m.voiceProfile)) {
        snprintf(buf, sizeof(buf), "Fn+V  %s%s%s", m.voiceDetected ? "Auto " : "",
                 m.voiceProfile ? ui::voiceName(m.voiceProfile, lang) : "?",
                 m.voiceAuto ? "   Fn+C OS" : "");
        d.drawText(8, 118, buf, m.voiceProfile ? kAccent : kWarn, 1);
    }
    d.flush();
}
