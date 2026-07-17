#include "mouse_engine.h"

#include <cmath>

namespace {
// 5 sensitivity levels, level 3 = 1.0 (guide §5.4).
constexpr float kSensScale[5] = {0.5f, 0.75f, 1.0f, 1.5f, 2.2f};
// Neutral capture accepts the window only if per-axis variance is below this
// (g^2): rejects a device being handled, accepts sensor noise.
constexpr float kCalibVarLimit = 0.005f;
// Samples whose magnitude is far from 1 g are shaking / free-fall, not a
// usable gravity direction: skip them.
constexpr float kMinNormG = 0.5f;
constexpr float kMaxNormG = 1.5f;

float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
}

void MouseEngine::configure(const MouseTuning& t) {
    tune_ = t;
    uint8_t lvl = t.sensLevel;
    if (lvl < 1) lvl = 1;
    if (lvl > 5) lvl = 5;
    sensScale_ = kSensScale[lvl - 1];
}

void MouseEngine::requestRecalibration() {
    calibrated_ = false;
    calibCount_ = 0;
    for (int i = 0; i < 3; ++i) calibSum_[i] = calibSumSq_[i] = 0;
    rezeroCount_ = 0;
    accX_ = accY_ = 0;
}

void MouseEngine::setMoveEnabled(bool en) {
    if (moveEnabled_ && !en) {
        // Drop whatever was accumulated so re-enabling does not jump.
        accX_ = accY_ = 0;
    }
    if (!moveEnabled_ && en) {
        // Engage: re-center on the pose held right now so the cursor starts
        // stationary regardless of how the device is being held.
        rezeroCount_ = kRezeroSamples;
        for (int i = 0; i < 3; ++i) rezeroSum_[i] = 0;
        accX_ = accY_ = 0;
    }
    moveEnabled_ = en;
}

void MouseEngine::feedCalibration(const AccelSample& a) {
    const float v[3] = {a.x, a.y, a.z};
    for (int i = 0; i < 3; ++i) {
        calibSum_[i] += v[i];
        calibSumSq_[i] += v[i] * v[i];
    }
    if (++calibCount_ < kCalibSamples) return;

    bool still = true;
    float mean[3];
    for (int i = 0; i < 3; ++i) {
        mean[i] = calibSum_[i] / kCalibSamples;
        const float var = calibSumSq_[i] / kCalibSamples - mean[i] * mean[i];
        if (var > kCalibVarLimit) still = false;
    }
    const float norm = std::sqrt(mean[0] * mean[0] + mean[1] * mean[1] + mean[2] * mean[2]);
    if (still && norm >= kMinNormG && norm <= kMaxNormG) {
        for (int i = 0; i < 3; ++i) neutral_[i] = mean[i] / norm;
        calibrated_ = true;
    }
    // Movement detected: throw the window away and collect again.
    calibCount_ = 0;
    for (int i = 0; i < 3; ++i) calibSum_[i] = calibSumSq_[i] = 0;
}

// Tilt (unitless, ~sin of the angle) -> px/s. Quadratic response: fine control
// near the center, full speed at maxTilt.
float MouseEngine::shape(float tilt) const {
    const float mag = tilt < 0 ? -tilt : tilt;
    if (mag <= tune_.deadzoneTilt) return 0;
    float u = (mag - tune_.deadzoneTilt) / (tune_.maxTilt - tune_.deadzoneTilt);
    if (u > 1.0f) u = 1.0f;
    const float v = tune_.maxSpeedPxS * u * u * sensScale_;
    return tilt < 0 ? -v : v;
}

void MouseEngine::feedAccel(const AccelSample& a, uint32_t dtUs) {
    if (!calibrated_) {
        feedCalibration(a);
        return;
    }
    if (!moveEnabled_) return;

    const float norm = std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
    if (norm < kMinNormG || norm > kMaxNormG) return;  // shaking / free-fall

    if (rezeroCount_ > 0) {
        // Engage re-center: average a short window, no motion until done.
        rezeroSum_[0] += a.x / norm;
        rezeroSum_[1] += a.y / norm;
        rezeroSum_[2] += a.z / norm;
        if (--rezeroCount_ == 0) {
            const float mx = rezeroSum_[0] / kRezeroSamples;
            const float my = rezeroSum_[1] / kRezeroSamples;
            const float mz = rezeroSum_[2] / kRezeroSamples;
            const float mn = std::sqrt(mx * mx + my * my + mz * mz);
            if (mn > 0) {
                neutral_[0] = mx / mn;
                neutral_[1] = my / mn;
                neutral_[2] = mz / mn;
            }
        }
        return;
    }

    const float tx = a.x / norm - neutral_[0];
    const float ty = a.y / norm - neutral_[1];
    const float dt = static_cast<float>(dtUs) * 1e-6f;
    accX_ += shape(tx) * tune_.rollSign * dt;
    accY_ += shape(ty) * tune_.pitchSign * dt;
}

void MouseEngine::takeDelta(int8_t& dx, int8_t& dy) {
    const float cx = clampf(accX_, -127.0f, 127.0f);
    const float cy = clampf(accY_, -127.0f, 127.0f);
    dx = static_cast<int8_t>(cx);
    dy = static_cast<int8_t>(cy);
    accX_ -= static_cast<float>(dx);
    accY_ -= static_cast<float>(dy);
    // Keep saturation from stockpiling into a long tail after a strong tilt.
    accX_ = clampf(accX_, -127.0f, 127.0f);
    accY_ = clampf(accY_, -127.0f, 127.0f);
}
