#pragma once
#include "../hal/i_motion_source.h"

// M5Unified BMI270 wrapper. Interrupt pin is not wired on the Adv, so the
// main loop polls at its own cadence (reference §12.6).
class ImuCardputer : public IMotionSource {
public:
    bool begin();  // false = IMU missing/broken -> caller falls back to arrow keys (D14)
    bool readAccel(AccelSample& out) override;

private:
    bool ok_ = false;
};
