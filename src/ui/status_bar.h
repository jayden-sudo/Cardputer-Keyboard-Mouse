#pragma once
#include <cstdint>

#include "../hal/i_display.h"
#include "../core/settings.h"

// Idle screen: 16px status strip (FR-14) + main area with the current mode
// and hints. Redraws only when the model changed (10 Hz tick, guide §8.1).
class StatusBar {
public:
    struct Model {
        Language language = Language::English;
        bool    usb = false;          // false = BLE
        uint8_t slot = 0;             // BLE slot 0..2
        uint8_t connState = 0;        // 0=idle, 1=advertising, 2=connected
        uint8_t mode = 2;             // InputMode
        bool    caps = false;
        bool    micActive = false;
        bool    voiceAuto = false;
        bool    voiceDetected = false;
        uint8_t voiceProfile = voice::Off;
        uint8_t sens = 3;
        int     battery = -1;         // percent, -1 unknown
        bool    calibrated = true;
        bool    moveEnabled = false;
        bool    arrowSource = false;
        bool    imuFailed = false;

        // Member-wise: memcmp would also compare the struct's padding bytes,
        // which are indeterminate in stack-built instances -> spurious redraws.
        bool operator==(const Model& o) const {
            return language == o.language && usb == o.usb && slot == o.slot && connState == o.connState &&
                   mode == o.mode && caps == o.caps && micActive == o.micActive && sens == o.sens &&
                   voiceAuto == o.voiceAuto && voiceDetected == o.voiceDetected &&
                   voiceProfile == o.voiceProfile &&
                   battery == o.battery && calibrated == o.calibrated &&
                   moveEnabled == o.moveEnabled && arrowSource == o.arrowSource &&
                   imuFailed == o.imuFailed;
        }
    };

    void setModel(const Model& m);
    void draw(IDisplay& d);           // no-op when nothing changed
    void invalidate() { dirty_ = true; }  // force a repaint (e.g. menu closed)

private:
    Model model_{};
    bool  dirty_ = true;
};
