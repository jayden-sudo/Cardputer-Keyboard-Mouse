#include <unity.h>

#include <cmath>
#include <cstdlib>

#include "../../src/core/mouse_engine.h"

void setUp() {}
void tearDown() {}

namespace {

constexpr uint32_t kDtUs = 5000;  // 200 Hz sampling

// Feed n identical samples (device resting in a fixed pose).
void feedConst(MouseEngine& e, float x, float y, float z, int n) {
    for (int i = 0; i < n; ++i) e.feedAccel({x, y, z}, kDtUs);
}

// Capture the neutral pose (default: flat, gravity on +Z), then engage
// movement and complete the engage re-zero window at the same pose.
void calibrate(MouseEngine& e, float nx = 0, float ny = 0, float nz = 1.0f) {
    feedConst(e, nx, ny, nz, 200);
    TEST_ASSERT_TRUE(e.calibrated());
    e.setMoveEnabled(true);
    feedConst(e, nx, ny, nz, 8);
}

// Total dx over n samples of a given left-right tilt (x component, |a| kept ~1g).
long totalDx(MouseEngine& e, float tx, int n) {
    const float tz = std::sqrt(1.0f - tx * tx);
    long sum = 0;
    for (int i = 0; i < n; ++i) {
        e.feedAccel({tx, 0, tz}, kDtUs);
        int8_t dx = 0, dy = 0;
        e.takeDelta(dx, dy, kDtUs);
        sum += dx;
    }
    return sum;
}

long totalDy(MouseEngine& e, float ty, int n) {
    const float tz = std::sqrt(1.0f - ty * ty);
    long sum = 0;
    for (int i = 0; i < n; ++i) {
        e.feedAccel({0, ty, tz}, kDtUs);
        int8_t dx = 0, dy = 0;
        e.takeDelta(dx, dy, kDtUs);
        sum += dy;
    }
    return sum;
}

// Feed n identical samples of an arbitrary pose and sum both deltas.
void sumDeltas(MouseEngine& e, float x, float y, float z, int n, long& sdx, long& sdy) {
    sdx = sdy = 0;
    for (int i = 0; i < n; ++i) {
        e.feedAccel({x, y, z}, kDtUs);
        int8_t dx = 0, dy = 0;
        e.takeDelta(dx, dy, kDtUs);
        sdx += dx;
        sdy += dy;
    }
}

void test_calibration_captures_neutral() {
    MouseEngine e;
    e.configure(MouseTuning{});
    TEST_ASSERT_FALSE(e.calibrated());
    calibrate(e, 0.05f, -0.03f, 0.998f);
    const AccelSample n = e.neutral();
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.05f, n.x);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, -0.03f, n.y);
}

void test_calibration_rejects_movement() {
    MouseEngine e;
    e.configure(MouseTuning{});
    // Wildly varying samples: window must be rejected.
    for (int i = 0; i < 200; ++i) {
        const float v = (i % 2 == 0) ? 0.5f : -0.5f;
        e.feedAccel({v, v, v}, kDtUs);
    }
    TEST_ASSERT_FALSE(e.calibrated());
    // A still window afterwards succeeds.
    calibrate(e);
}

void test_deadzone_zero_output() {
    MouseEngine e;
    e.configure(MouseTuning{});
    calibrate(e);
    TEST_ASSERT_EQUAL(0, totalDx(e, 0.05f, 400));  // 0.05 < 0.06 deadzone
}

void test_speed_monotonic_with_tilt() {
    MouseEngine e1, e2, e3;
    MouseTuning t{};
    e1.configure(t); e2.configure(t); e3.configure(t);
    calibrate(e1); calibrate(e2); calibrate(e3);
    const long d1 = labs(totalDx(e1, 0.10f, 200));
    const long d2 = labs(totalDx(e2, 0.25f, 200));
    const long d3 = labs(totalDx(e3, 0.45f, 200));
    TEST_ASSERT_TRUE(d1 > 0);
    TEST_ASSERT_TRUE(d2 > d1);
    TEST_ASSERT_TRUE(d3 > d2);
}

void test_direction_signs() {
    MouseEngine e;
    e.configure(MouseTuning{});
    calibrate(e);
    // Left side lower (+x tilt with X pointing right) -> cursor left (dx < 0).
    TEST_ASSERT_TRUE(totalDx(e, 0.3f, 100) < 0);
    // Top side lower (-y tilt with Y pointing to the top edge) -> cursor up (dy < 0).
    MouseEngine e2;
    e2.configure(MouseTuning{});
    calibrate(e2);
    TEST_ASSERT_TRUE(totalDy(e2, -0.3f, 100) < 0);
}

void test_speed_saturates_at_max_tilt() {
    MouseEngine e1, e2;
    MouseTuning t{};
    e1.configure(t); e2.configure(t);
    calibrate(e1); calibrate(e2);
    const long dMax = labs(totalDx(e1, 0.45f, 200));
    const long dOver = labs(totalDx(e2, 0.90f, 200));
    TEST_ASSERT_TRUE(labs(dMax - dOver) <= 2);  // same saturated speed
}

void test_fraction_accumulates() {
    MouseEngine e;
    e.configure(MouseTuning{});
    calibrate(e);
    // Barely above deadzone: per-tick output far below 1 px, but it must not vanish.
    const long total = labs(totalDx(e, 0.08f, 2000));  // 10 s of slight tilt
    TEST_ASSERT_TRUE(total > 0);
}

void test_delta_clamped_to_127() {
    MouseEngine e;
    MouseTuning t;
    t.maxSpeedPxS = 10000;
    e.configure(t);
    calibrate(e);
    e.feedAccel({0.9f, 0, 0.436f}, kDtUs);
    int8_t dx = 0, dy = 0;
    e.takeDelta(dx, dy, 16000);
    TEST_ASSERT_EQUAL_INT8(-127, dx);
    e.feedAccel({0, 0, 1}, kDtUs);
    e.takeDelta(dx, dy, kDtUs);
    TEST_ASSERT_EQUAL(0, dx);
}

void test_velocity_expires_and_stops_on_invalid_samples_or_stalls() {
    MouseEngine e;
    calibrate(e);
    int8_t dx, dy;
    const AccelSample tilt{0.4f, 0, 0.92f};
    e.feedAccel(tilt, kDtUs);
    e.takeDelta(dx, dy, 4000);
    TEST_ASSERT_LESS_THAN(0, dx);
    e.takeDelta(dx, dy, 4000);
    TEST_ASSERT_LESS_THAN(0, dx);
    e.takeDelta(dx, dy, 16000);
    TEST_ASSERT_EQUAL(0, dx);
    e.feedAccel(tilt, kDtUs);
    e.feedAccel({0, 0, 0}, kDtUs);
    e.takeDelta(dx, dy, 4000);
    TEST_ASSERT_EQUAL(0, dx);
    e.feedAccel(tilt, kDtUs);
    e.takeDelta(dx, dy, 60000);
    TEST_ASSERT_EQUAL(0, dx);
    e.feedAccel(tilt, kDtUs);
    e.feedAccel({-tilt.x, 0, tilt.z}, kDtUs);
    e.takeDelta(dx, dy, 4000);
    TEST_ASSERT_GREATER_THAN(0, dx);
}

void test_sensitivity_levels_scale() {
    MouseEngine lo, hi;
    MouseTuning t{};
    t.sensLevel = 1; lo.configure(t);
    t.sensLevel = 5; hi.configure(t);
    calibrate(lo); calibrate(hi);
    const long dLo = labs(totalDx(lo, 0.3f, 200));
    const long dHi = labs(totalDx(hi, 0.3f, 200));
    TEST_ASSERT_TRUE(dHi > dLo * 3);  // 2.2 / 0.5 = 4.4x expected
}

void test_move_disabled_discards() {
    MouseEngine e;
    e.configure(MouseTuning{});
    calibrate(e);
    e.setMoveEnabled(false);
    for (int i = 0; i < 100; ++i) e.feedAccel({0.3f, 0, 0.954f}, kDtUs);
    int8_t dx = 0, dy = 0;
    e.takeDelta(dx, dy, kDtUs);
    TEST_ASSERT_EQUAL_INT8(0, dx);
    TEST_ASSERT_EQUAL_INT8(0, dy);
    // Re-enable: no jump from stale samples.
    e.setMoveEnabled(true);
    e.takeDelta(dx, dy, kDtUs);
    TEST_ASSERT_EQUAL_INT8(0, dx);
}

void test_shake_samples_ignored() {
    MouseEngine e;
    e.configure(MouseTuning{});
    calibrate(e);
    // Magnitude far from 1 g (shaking / free-fall): no cursor motion.
    for (int i = 0; i < 100; ++i) e.feedAccel({0, 0, 3.0f}, kDtUs);
    for (int i = 0; i < 100; ++i) e.feedAccel({0.3f, 0, 0.1f}, kDtUs);
    int8_t dx = 0, dy = 0;
    e.takeDelta(dx, dy, kDtUs);
    TEST_ASSERT_EQUAL_INT8(0, dx);
    TEST_ASSERT_EQUAL_INT8(0, dy);
}

void test_engage_recenters_on_current_pose() {
    MouseEngine e;
    e.configure(MouseTuning{});
    calibrate(e);                        // neutral = flat, engaged
    e.setMoveEnabled(false);
    // The user now holds the device tilted and engages the mouse.
    e.setMoveEnabled(true);
    feedConst(e, 0.3f, 0, 0.954f, 8);    // re-zero window at the tilted pose
    int8_t dx = 0, dy = 0;
    e.takeDelta(dx, dy, kDtUs);
    TEST_ASSERT_EQUAL_INT8(0, dx);       // no motion during the capture
    // Holding the engage pose: the cursor must not move by itself.
    TEST_ASSERT_EQUAL(0, totalDx(e, 0.3f, 400));
    TEST_ASSERT_FLOAT_WITHIN(0.02f, 0.3f, e.neutral().x);
    // Tilting further away from the new neutral moves again.
    TEST_ASSERT_TRUE(labs(totalDx(e, 0.55f, 100)) > 0);
}

// Upright grip (top edge up, gravity on +Y): pitch must be first order with
// distinguishable signs — the naive x/y readout only sees a second-order,
// always-positive cos term here and the cursor could not move up at all.
void test_vertical_grip_pitch_first_order() {
    MouseEngine e;
    e.configure(MouseTuning{});
    calibrate(e, 0, 1.0f, 0);
    long dx = 0, dy = 0;
    // Holding the neutral pose: still.
    sumDeltas(e, 0, 1.0f, 0, 200, dx, dy);
    TEST_ASSERT_EQUAL(0, dx);
    TEST_ASSERT_EQUAL(0, dy);
    // Dip the top edge away from the user (rotate back toward flat).
    sumDeltas(e, 0, 0.954f, 0.3f, 100, dx, dy);
    TEST_ASSERT_TRUE(dy < 0);  // cursor up, same as the flat-grip motion
    // Pull the top edge toward the user (past vertical).
    sumDeltas(e, 0, 0.954f, -0.3f, 100, dx, dy);
    TEST_ASSERT_TRUE(dy > 0);  // cursor down
}

// The same physical tilt angle must produce the same speed in every grip
// (cross-grip hand-feel consistency).
void test_vertical_grip_matches_flat_speed() {
    MouseEngine flat, vert;
    flat.configure(MouseTuning{});
    vert.configure(MouseTuning{});
    calibrate(flat);
    calibrate(vert, 0, 1.0f, 0);
    const long dFlat = totalDy(flat, -0.3f, 200);      // flat: top edge dipped
    long dx = 0, dVert = 0;
    sumDeltas(vert, 0, 0.954f, 0.3f, 200, dx, dVert);  // upright: top edge dipped
    TEST_ASSERT_TRUE(dFlat < 0 && dVert < 0);
    TEST_ASSERT_TRUE(labs(dFlat - dVert) <= 2);
}

// Upright grip: steering (dipping the left/right edge) moves x only.
void test_vertical_grip_steering_moves_x() {
    MouseEngine e;
    e.configure(MouseTuning{});
    calibrate(e, 0, 1.0f, 0);
    long dx = 0, dy = 0;
    sumDeltas(e, 0.3f, 0.954f, 0, 100, dx, dy);  // left edge lower
    TEST_ASSERT_TRUE(dx < 0);                    // cursor left, same as flat grip
    TEST_ASSERT_EQUAL(0, dy);
}

// Device resting on its side (device X vertical): the e_right anchor
// degenerates and the basis must rebuild from device Y instead — both axes
// keep responding, no NaN poisoning.
void test_side_grip_anchor_fallback() {
    MouseEngine e;
    e.configure(MouseTuning{});
    calibrate(e, 1.0f, 0, 0);
    long dx = 0, dy = 0;
    sumDeltas(e, 0.954f, 0.3f, 0, 100, dx, dy);  // pitch around the Y anchor
    TEST_ASSERT_TRUE(dy != 0);
    TEST_ASSERT_EQUAL(0, dx);
    sumDeltas(e, 0.954f, 0, 0.3f, 100, dx, dy);  // tilt on the rebuilt right axis
    TEST_ASSERT_TRUE(dx != 0);
    TEST_ASSERT_EQUAL(0, dy);
}

void test_request_recalibration_moves_neutral() {
    MouseEngine e;
    e.configure(MouseTuning{});
    calibrate(e);
    e.requestRecalibration();
    TEST_ASSERT_FALSE(e.calibrated());
    // New neutral: a tilted resting pose becomes the zero point.
    calibrate(e, 0.2f, 0, 0.9798f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.2f, e.neutral().x);
    // Holding that pose produces no motion.
    TEST_ASSERT_EQUAL(0, totalDx(e, 0.2f, 200));
}

} // namespace

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_calibration_captures_neutral);
    RUN_TEST(test_calibration_rejects_movement);
    RUN_TEST(test_deadzone_zero_output);
    RUN_TEST(test_speed_monotonic_with_tilt);
    RUN_TEST(test_direction_signs);
    RUN_TEST(test_speed_saturates_at_max_tilt);
    RUN_TEST(test_fraction_accumulates);
    RUN_TEST(test_delta_clamped_to_127);
    RUN_TEST(test_velocity_expires_and_stops_on_invalid_samples_or_stalls);
    RUN_TEST(test_sensitivity_levels_scale);
    RUN_TEST(test_move_disabled_discards);
    RUN_TEST(test_shake_samples_ignored);
    RUN_TEST(test_engage_recenters_on_current_pose);
    RUN_TEST(test_vertical_grip_pitch_first_order);
    RUN_TEST(test_vertical_grip_matches_flat_speed);
    RUN_TEST(test_vertical_grip_steering_moves_x);
    RUN_TEST(test_side_grip_anchor_fallback);
    RUN_TEST(test_request_recalibration_moves_neutral);
    return UNITY_END();
}
