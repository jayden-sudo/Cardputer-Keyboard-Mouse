#include "status_bar.h"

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

    // Main area.
    static const char* kModeTitle[3] = {"Keyboard", "Mouse", "Kbd + Mouse"};
    d.drawText(8, 34, kModeTitle[m.mode <= 2 ? m.mode : 2], kText, 3);

    int y = 68;
    if (m.mode != 0) {  // cursor-related hints
        if (m.imuFailed) {
            d.drawText(8, y, "IMU unavailable: arrow-key cursor", kWarn, 1);
            y += 14;
        }
        if (m.arrowSource) {
            if (m.mode == 1) {
                d.drawText(8, y, "; , . / = move   j/k = L/R  u/n = wheel", kAccent, 1);
            } else {
                d.drawText(8, y, "Arrow cursor works in Mouse mode only", kDim, 1);
            }
            y += 14;
        } else if (!m.calibrated) {
            d.drawText(8, y, "CALIBRATING - keep the device still", kWarn, 1);
            y += 14;
        } else {
            d.drawText(8, y, m.moveEnabled ? "cursor: MOVING" : "cursor: HOLD", m.moveEnabled ? kGood : kDim, 1);
            y += 14;
            if (m.mode == 1) {
                d.drawText(8, y, ", . ; / m Enter = buttons  others = clutch", kDim, 1);
                y += 14;
            } else {
                d.drawText(8, y, "Opt+,/. ; m = mouse  BtnA = click", kDim, 1);
                y += 14;
            }
        }
    }

    d.drawText(8, 108, "Fn+Space: mode    BtnA hold: menu", kDim, 1);
    if (!m.usb && m.connState == 1) {
        d.drawText(8, 122, "Pair from the host's Bluetooth list", kDim, 1);
    }
    d.flush();
}
