#pragma once
#include "../core/mouse_engine.h"

// Cardputer ADV +Y points toward the display edge. Keep the last landscape
// orientation when the keyboard is flat, sideways or moving quickly.
class ScreenOrientation {
public:
    void feed(const AccelSample& a, uint32_t nowMs) {
        const float g2 = a.x * a.x + a.y * a.y + a.z * a.z;
        const bool opposite = flipped_ ? a.y > 0.75f : a.y < -0.75f;
        if (!opposite || !(g2 >= 0.81f && g2 <= 1.21f)) {
            pending_ = false;
            return;
        }
        if (!pending_ || nowMs - lastMs_ > 100) {
            pending_ = true;
            sinceMs_ = nowMs;
        }
        lastMs_ = nowMs;
        if (nowMs - sinceMs_ >= 400) {
            flipped_ = !flipped_;
            pending_ = false;
        }
    }

    bool flipped(uint8_t mode) const {
        return mode == 0 ? flipped_ : mode == 2;
    }

private:
    bool flipped_ = false;
    bool pending_ = false;
    uint32_t sinceMs_ = 0, lastMs_ = 0;
};
