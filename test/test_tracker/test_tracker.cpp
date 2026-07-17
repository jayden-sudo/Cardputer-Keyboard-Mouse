#include <unity.h>

#include <vector>

#include "../../src/core/key_state_tracker.h"

void setUp() {}
void tearDown() {}

namespace {

using Event = KeyStateTracker::Event;

std::vector<Event> run(KeyStateTracker& t, uint64_t mask) {
    std::vector<Event> ev;
    t.update(mask, [&](Event e) { ev.push_back(e); });
    return ev;
}

void test_single_press_release() {
    KeyStateTracker t;
    auto ev = run(t, 1ULL << 10);
    TEST_ASSERT_EQUAL(1, static_cast<int>(ev.size()));
    TEST_ASSERT_EQUAL_UINT8(10, ev[0].keyId);
    TEST_ASSERT_TRUE(ev[0].down);

    ev = run(t, 0);
    TEST_ASSERT_EQUAL(1, static_cast<int>(ev.size()));
    TEST_ASSERT_EQUAL_UINT8(10, ev[0].keyId);
    TEST_ASSERT_FALSE(ev[0].down);
}

void test_no_change_no_events() {
    KeyStateTracker t;
    run(t, 1ULL << 3);
    auto ev = run(t, 1ULL << 3);
    TEST_ASSERT_EQUAL(0, static_cast<int>(ev.size()));
}

void test_multi_key_same_frame() {
    KeyStateTracker t;
    auto ev = run(t, (1ULL << 1) | (1ULL << 20) | (1ULL << 55));
    TEST_ASSERT_EQUAL(3, static_cast<int>(ev.size()));
    for (const auto& e : ev) TEST_ASSERT_TRUE(e.down);

    // Swap in the same frame: release two, press one.
    ev = run(t, (1ULL << 1) | (1ULL << 30));
    TEST_ASSERT_EQUAL(3, static_cast<int>(ev.size()));
    int downs = 0, ups = 0;
    for (const auto& e : ev) (e.down ? downs : ups)++;
    TEST_ASSERT_EQUAL(1, downs);
    TEST_ASSERT_EQUAL(2, ups);
}

void test_all_ones_boundary() {
    KeyStateTracker t;
    const uint64_t all = (1ULL << 56) - 1;
    int total = 0;
    // 56 changes take ceil(56/8) = 7 calls of up-to-8 events.
    for (int i = 0; i < 7; ++i) {
        auto ev = run(t, all);
        TEST_ASSERT_TRUE(ev.size() <= 8);
        total += static_cast<int>(ev.size());
    }
    TEST_ASSERT_EQUAL(56, total);
    // Fully synced now.
    TEST_ASSERT_EQUAL(0, static_cast<int>(run(t, all).size()));
}

void test_bits_above_55_ignored() {
    KeyStateTracker t;
    auto ev = run(t, 0xFF00000000000000ULL);
    TEST_ASSERT_EQUAL(0, static_cast<int>(ev.size()));
}

void test_pending_surplus_emitted_next_call() {
    KeyStateTracker t;
    const uint64_t ten = (1ULL << 10) - 1;  // 10 keys pressed at once
    auto ev = run(t, ten);
    TEST_ASSERT_EQUAL(8, static_cast<int>(ev.size()));
    ev = run(t, ten);
    TEST_ASSERT_EQUAL(2, static_cast<int>(ev.size()));
}

} // namespace

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_single_press_release);
    RUN_TEST(test_no_change_no_events);
    RUN_TEST(test_multi_key_same_frame);
    RUN_TEST(test_all_ones_boundary);
    RUN_TEST(test_bits_above_55_ignored);
    RUN_TEST(test_pending_surplus_emitted_next_call);
    return UNITY_END();
}
