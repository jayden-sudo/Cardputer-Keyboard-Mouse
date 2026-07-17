#include "imu_cardputer.h"

#include <M5Cardputer.h>

bool ImuCardputer::begin() {
    ok_ = M5.Imu.isEnabled();
    return ok_;
}

bool ImuCardputer::readAccel(AccelSample& out) {
    if (!ok_) return false;
    if (M5.Imu.update() == 0) return false;  // no fresh sample yet
    return M5.Imu.getAccel(&out.x, &out.y, &out.z);  // g
}
