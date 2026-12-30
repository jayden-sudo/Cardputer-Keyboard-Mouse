#include <unity.h>
#include <initializer_list>

#include "../../src/core/input_router.h"

void setUp() {}
void tearDown() {}

namespace {

constexpr uint32_t kDtUs = 5000;

// Key IDs used below (row*14+col).
constexpr uint8_t kA = 30, kB = 49, kQ = 15, kW = 16, kE = 17, kR = 18, kT = 19, kY = 20;
constexpr uint8_t kI = 22;

struct Fixture {
    Settings settings;
    MouseEngine engine;
    InputRouter router;

    explicit Fixture(uint8_t mode = 2, uint8_t cursorSource = 0, uint8_t clutch = 0) {
        settings.inputMode = mode;
        settings.cursorSource = cursorSource;
        settings.clutchMode = clutch;
        engine.configure(MouseTuning{});
        router.attach(&engine, &settings);
    }

    void calibrateEngine() {
        for (int i = 0; i < 200; ++i) engine.feedAccel({0, 0, 1.0f}, kDtUs);
        TEST_ASSERT_TRUE(engine.calibrated());
    }
    void tilt(float tx, int n = 20) {
        for (int i = 0; i < n; ++i) engine.feedAccel({tx, 0, 0.94f}, kDtUs);
    }
    // Complete the engage re-zero window while holding the flat pose.
    void settle(int n = 8) {
        for (int i = 0; i < n; ++i) engine.feedAccel({0, 0, 1.0f}, kDtUs);
    }
    void key(uint8_t id, bool down) { router.onKeyEvent(id, down); }
};

bool reportHas(const KeyboardReport& r, uint8_t usage) {
    for (const auto k : r.keys) {
        if (k == usage) return true;
    }
    return false;
}

int reportKeyCount(const KeyboardReport& r) {
    int n = 0;
    for (const auto k : r.keys) {
        if (k != 0) ++n;
    }
    return n;
}

// ---- keyboard mode -----------------------------------------------------

void test_keyboard_mode_plain_and_fn_layer() {
    Fixture f(0);
    f.router.collect(1000);
    f.key(kA, true);
    auto out = f.router.collect(1004);
    TEST_ASSERT_TRUE(out.kbDirty);
    TEST_ASSERT_TRUE(reportHas(out.kb, 0x04));
    f.key(kA, false);
    out = f.router.collect(1008);
    TEST_ASSERT_TRUE(out.kbDirty);
    TEST_ASSERT_EQUAL(0, reportKeyCount(out.kb));

    // Fn+; = Up arrow, and the mouse keys type normally in keyboard mode.
    f.key(keyid::Fn, true);
    f.key(keyid::Semicolon, true);
    out = f.router.collect(1012);
    TEST_ASSERT_TRUE(reportHas(out.kb, 0x52));
    f.key(keyid::Semicolon, false);
    f.key(keyid::Fn, false);
    f.router.collect(1016);
    f.key(keyid::Comma, true);
    out = f.router.collect(1020);
    TEST_ASSERT_TRUE(reportHas(out.kb, 0x36));
    f.key(keyid::Comma, false);
    f.router.collect(1024);
}

void test_keyboard_mode_modifiers() {
    Fixture f(0);
    f.router.collect(1000);
    f.key(42, true);              // Ctrl
    f.key(43, true);              // Opt -> LGui (plain modifier in keyboard mode)
    auto out = f.router.collect(1004);
    TEST_ASSERT_TRUE(out.kbDirty);
    TEST_ASSERT_EQUAL_UINT8(0x01 | 0x08, out.kb.modifiers);
    f.key(42, false);
    f.key(43, false);
    out = f.router.collect(1008);
    TEST_ASSERT_EQUAL_UINT8(0, out.kb.modifiers);
}

void test_keyboard_mode_no_mouse_actions() {
    Fixture f(0);
    f.router.collect(1000);
    f.router.onButtonA(true);
    f.router.collect(1100);
    f.router.onButtonA(false);   // short press
    auto out = f.router.collect(1104);
    TEST_ASSERT_FALSE(out.msDirty);
}

// Replay a steady tilt with independent IMU and HID clocks, as in loop().
void checkSteadyTilt(int sampleMs) {
    Fixture f;
    f.calibrateEngine();
    f.router.collect(1000);
    f.settle();
    int minStep = 127, maxStep = 0, total = 0, gaps = 0;
    for (int ms = 1; ms <= 1100; ++ms) {
        if (ms % sampleMs == 0) f.engine.feedAccel({0.35f, 0, 0.94f}, sampleMs * 1000);
        if (ms % 4 != 0) continue;
        const auto out = f.router.collect(1000 + ms);
        if (ms <= 100) continue;
        const int step = -out.ms.dx;
        if (!step) ++gaps;
        if (step < minStep) minStep = step;
        if (step > maxStep) maxStep = step;
        total += step;
    }
    TEST_ASSERT_EQUAL(0, gaps);
    TEST_ASSERT_TRUE(maxStep - minStep <= 1);
    TEST_ASSERT_INT_WITHIN(2, 494, total);
}

void test_steady_tilt_has_even_hid_steps() {
    checkSteadyTilt(5);
    checkSteadyTilt(10);
}

// ---- Fn+V host dictation ------------------------------------------------

void test_auto_voice_uses_only_one_host_shortcut() {
    struct Case { std::initializer_list<int> lengths; uint8_t host, modifier, key; };
    const Case cases[] = {
        {{255, 4, 255}, voice::Windows, mod::LGui, 0x0B},
        {{2, 4, 2, 32, 255}, voice::Mac, mod::LCtrl | mod::LShift, 0x07},
        {{255, 255, 255, 255}, voice::Android, 0, 0},
        {{255, 255}, voice::Off, 0, 0},
        {{2, 4, 2, 20}, voice::Off, 0, 0}
    };
    for (const auto& c : cases) {
        voice::UsbHints hints;
        for (auto length : c.lengths) hints.observe(length);
        TEST_ASSERT_EQUAL(c.host, hints.guess());
        Fixture f;
        f.settings.dictation = voice::Auto;
        f.settings.transport = 1;
        f.settings.usbMic = 1;
        f.router.setAutoHost(hints.guess());
        f.key(keyid::Fn, true);
        f.key(keyid::KeyV, true);
        const auto out = f.router.collect(100);
        TEST_ASSERT_TRUE(f.router.micHeld());
        TEST_ASSERT_EQUAL(c.key != 0, out.kbDirty);
        TEST_ASSERT_EQUAL(c.key, out.kb.keys[0]);
        TEST_ASSERT_EQUAL(c.modifier, out.kb.modifiers);
        TEST_ASSERT_EQUAL(c.host == voice::Android, out.consumerDirty);
        TEST_ASSERT_EQUAL(c.host == voice::Android ? 0xd8 : 0, out.consumer);
        const auto release = f.router.collect(104);
        TEST_ASSERT_EQUAL(out.kbDirty, release.kbDirty);
        TEST_ASSERT_EQUAL(out.consumerDirty, release.consumerDirty);
        TEST_ASSERT_TRUE(release.kb == KeyboardReport{} && release.consumer == 0);
    }
}

void test_auto_host_cycle_is_local_and_disconnect_cancels_retry() {
    Fixture f;
    f.settings.dictation = voice::Auto;
    f.key(keyid::Fn, true);
    f.key(keyid::KeyC, true);
    TEST_ASSERT_TRUE(f.router.takeHostCycle());
    TEST_ASSERT_FALSE(f.router.takeHostCycle());
    const auto choose = f.router.collect(100);
    TEST_ASSERT_FALSE(choose.kbDirty || choose.consumerDirty || f.router.micHeld());
    f.key(keyid::KeyC, false);
    f.router.setAutoHost(voice::Android);
    f.key(keyid::KeyV, true);
    f.router.retryConsumer(f.router.collect(104).consumer);
    f.router.setAutoHost(voice::Off);
    f.router.setAutoHost(voice::Windows);
    const auto after = f.router.collect(108);
    TEST_ASSERT_FALSE(after.kbDirty || after.consumerDirty);
    f.key(keyid::KeyV, false);
    f.settings.dictation = voice::Mac;
    f.key(keyid::KeyV, true);
    TEST_ASSERT_EQUAL(0x07, f.router.collect(112).kb.keys[0]);
}

void test_dictation_shortcuts_once_per_press() {
    struct Case { uint8_t mode, profile, modifiers, usage; };
    const Case cases[] = {
        {0, 1, mod::LGui, 0x0B},
        {2, 2, mod::LCtrl | mod::LShift, 0x07},
        {2, 3, mod::LGui, 0x07},
    };
    for (const auto& c : cases) {
        Fixture f(c.mode);
        f.settings.dictation = c.profile;
        f.key(keyid::Fn, true);
        f.key(keyid::KeyV, true);
        auto out = f.router.collect(1000);
        TEST_ASSERT_TRUE(out.kbDirty);
        TEST_ASSERT_EQUAL_UINT8(c.modifiers, out.kb.modifiers);
        TEST_ASSERT_EQUAL(1, reportKeyCount(out.kb));
        TEST_ASSERT_EQUAL_UINT8(c.usage, out.kb.keys[0]);
        if (c.mode == 2) TEST_ASSERT_FALSE(f.router.cursorMoveEnabled());
        out = f.router.collect(1004);
        TEST_ASSERT_TRUE(out.kbDirty);
        TEST_ASSERT_TRUE(out.kb == KeyboardReport{});
        f.key(keyid::KeyV, true);  // repeated down event
        TEST_ASSERT_FALSE(f.router.collect(1500).kbDirty);
        f.key(keyid::KeyV, false);
        f.key(keyid::KeyV, true);
        TEST_ASSERT_TRUE(f.router.collect(1504).kbDirty);
        f.key(keyid::Fn, false);
        f.key(keyid::KeyV, false);
        out = f.router.collect(1508);
        TEST_ASSERT_TRUE(out.kbDirty && out.kb == KeyboardReport{});
        f.key(keyid::KeyV, true);
        out = f.router.collect(1512);
        TEST_ASSERT_EQUAL_UINT8(0x19, out.kb.keys[0]);  // plain V
        TEST_ASSERT_EQUAL_UINT8(0, out.kb.modifiers);
    }
}

void test_android_consumer_press_release_and_retry() {
    for (int transport = 0; transport < 2; ++transport) {
        Fixture f;
        f.settings.transport = transport;
        f.settings.dictation = 4;
        f.settings.usbMic = 1;
        f.key(keyid::Fn, true);
        f.key(keyid::KeyV, true);
        auto out = f.router.collect(10);
        TEST_ASSERT_TRUE(out.consumerDirty && !out.kbDirty);
        TEST_ASSERT_EQUAL_HEX16(0xd8, out.consumer);
        TEST_ASSERT_EQUAL(transport, f.router.micHeld());
        f.router.retryConsumer(out.consumer);
        TEST_ASSERT_EQUAL_HEX16(0xd8, f.router.collect(14).consumer);
        f.router.setSuspended(true);
        TEST_ASSERT_FALSE(f.router.micHeld());
        out = f.router.collect(18);
        TEST_ASSERT_TRUE(out.consumerDirty && !out.consumer);
        f.router.retryConsumer(0);
        TEST_ASSERT_TRUE(f.router.collect(22).consumerDirty);
        TEST_ASSERT_FALSE(f.router.collect(26).consumerDirty);
    }
}

void test_android_does_not_replay_failed_press_after_key_up() {
    Fixture f;
    f.settings.dictation = 4;
    f.key(keyid::Fn, true);
    f.key(keyid::KeyV, true);
    f.router.retryConsumer(f.router.collect(4).consumer);
    f.key(keyid::KeyV, false);
    auto out = f.router.collect(8);
    TEST_ASSERT_FALSE(out.consumerDirty);
    TEST_ASSERT_FALSE(out.kbDirty);
}

void test_usb_mic_without_shortcut_stops_on_either_key() {
    for (auto key : {keyid::Fn, keyid::KeyV}) {
        Fixture f;
        f.settings.transport = 1;
        f.settings.usbMic = 1;
        f.key(keyid::Fn, true);
        f.key(keyid::KeyV, true);
        TEST_ASSERT_TRUE(f.router.micHeld());
        const auto out = f.router.collect(100);
        TEST_ASSERT_FALSE(out.kbDirty || out.consumerDirty);
        f.key(key, false);
        TEST_ASSERT_FALSE(f.router.micHeld());
        f.router.setSuspended(true);
        f.key(key, true);
        f.router.setSuspended(false);
        TEST_ASSERT_FALSE(f.router.micHeld());
    }
}

void test_dictation_off_invalid_or_mouse() {
    Fixture f;
    f.key(keyid::Fn, true);
    f.key(keyid::KeyV, true);
    TEST_ASSERT_FALSE(f.router.collect(1000).kbDirty);
    f.key(keyid::KeyV, false);
    f.settings.dictation = 6;
    f.key(keyid::KeyV, true);
    TEST_ASSERT_FALSE(f.router.collect(1004).kbDirty);

    Fixture mouse(1);
    mouse.settings.dictation = 1;
    mouse.key(keyid::Fn, true);
    mouse.key(keyid::KeyV, true);
    TEST_ASSERT_FALSE(mouse.router.collect(1000).kbDirty);
}

void test_dictation_never_combines_with_other_keys() {
    const uint8_t others[] = {42, kA, keyid::Opt};
    for (auto id : others) {
        Fixture f;
        f.settings.dictation = 1;
        f.key(id, true);
        auto before = f.router.collect(1000);
        f.key(keyid::Fn, true);
        f.key(keyid::KeyV, true);
        TEST_ASSERT_FALSE(f.router.collect(1004).kbDirty);
        f.key(id, false);
        auto out = f.router.collect(1008);
        TEST_ASSERT_EQUAL(before.kbDirty, out.kbDirty);
        TEST_ASSERT_TRUE(out.kb == KeyboardReport{});
    }
    Fixture f;
    f.settings.dictation = 2;
    f.key(keyid::Fn, true);
    f.key(keyid::KeyV, true);
    f.key(keyid::Comma, true);  // later in the same scan
    auto out = f.router.collect(1000);
    TEST_ASSERT_EQUAL_UINT8(0, out.kb.modifiers);
    TEST_ASSERT_EQUAL_UINT8(0x50, out.kb.keys[0]);
}

void test_dictation_retry_and_isolated_release() {
    Fixture f;
    f.settings.dictation = 1;
    f.key(keyid::Fn, true);
    f.key(keyid::KeyV, true);
    auto press = f.router.collect(1000);
    f.router.keepKbDirty();
    auto out = f.router.collect(1004);
    TEST_ASSERT_TRUE(out.kbDirty && out.kb == press.kb);
    f.key(keyid::Fn, false);
    f.key(kA, true);
    out = f.router.collect(1008);
    TEST_ASSERT_TRUE(out.kbDirty && out.kb == KeyboardReport{});
    f.router.keepKbDirty();
    out = f.router.collect(1012);
    TEST_ASSERT_TRUE(out.kbDirty && out.kb == KeyboardReport{});
    out = f.router.collect(1016);
    TEST_ASSERT_EQUAL_UINT8(0x04, out.kb.keys[0]);
    TEST_ASSERT_EQUAL_UINT8(0, out.kb.modifiers);
}

void test_dictation_cancel_on_release_after_failed_send() {
    Fixture f;
    f.settings.dictation = 1;
    f.key(keyid::Fn, true);
    f.key(keyid::KeyV, true);
    TEST_ASSERT_TRUE(f.router.collect(1000).kbDirty);
    f.router.keepKbDirty();
    f.key(keyid::KeyV, false);
    auto out = f.router.collect(1004);
    TEST_ASSERT_TRUE(out.kbDirty && out.kb == KeyboardReport{});
    TEST_ASSERT_FALSE(f.router.collect(1008).kbDirty);
}

void test_dictation_mode_switch_and_menu_cancel() {
    Fixture f;
    f.settings.dictation = 3;
    f.key(keyid::Fn, true);
    f.key(keyid::KeyV, true);
    TEST_ASSERT_TRUE(f.router.collect(1000).kbDirty);
    f.key(keyid::Space, true);
    auto out = f.router.collect(1004);
    TEST_ASSERT_TRUE(out.kbDirty && out.kb == KeyboardReport{});
    TEST_ASSERT_TRUE(f.router.mode() == InputMode::Keyboard);
    f.key(keyid::Space, false);
    f.key(keyid::KeyV, false);
    f.key(keyid::KeyV, true);
    TEST_ASSERT_EQUAL_UINT8(0x07, f.router.collect(1008).kb.keys[0]);
    f.router.setSuspended(true);
    out = f.router.collect(1012);
    TEST_ASSERT_TRUE(out.kbDirty && out.kb == KeyboardReport{});
    f.router.keepKbDirty();
    out = f.router.collect(1016);
    TEST_ASSERT_TRUE(out.kbDirty && out.kb == KeyboardReport{});
    TEST_ASSERT_FALSE(out.msDirty);
    f.key(keyid::KeyV, false);
    f.key(keyid::KeyV, true);
    TEST_ASSERT_FALSE(f.router.collect(1020).kbDirty);
    f.router.setSuspended(false);
    out = f.router.collect(1024);
    TEST_ASSERT_TRUE(out.kbDirty && out.kb == KeyboardReport{});
    TEST_ASSERT_FALSE(f.router.collect(1028).kbDirty);
}

// ---- Fn+Space mode switch ----------------------------------------------

void test_fn_space_cycles_without_leaking_space() {
    Fixture f(2);
    f.router.collect(1000);
    TEST_ASSERT_EQUAL(2, static_cast<int>(f.router.mode()));

    f.key(keyid::Fn, true);
    f.key(keyid::Space, true);
    TEST_ASSERT_EQUAL(0, static_cast<int>(f.router.mode()));  // Combo -> Keyboard
    auto out = f.router.collect(1004);
    TEST_ASSERT_FALSE(reportHas(out.kb, 0x2C));               // no Space leaked
    f.key(keyid::Space, false);
    f.key(keyid::Fn, false);

    // Cycle through all three modes.
    f.key(keyid::Fn, true);
    f.key(keyid::Space, true);
    TEST_ASSERT_EQUAL(1, static_cast<int>(f.router.mode()));
    f.key(keyid::Space, false);
    f.key(keyid::Space, true);
    TEST_ASSERT_EQUAL(2, static_cast<int>(f.router.mode()));
    f.key(keyid::Space, false);
    f.key(keyid::Fn, false);

    // Plain Space still types afterwards.
    f.router.collect(1008);
    f.key(keyid::Space, true);
    out = f.router.collect(1012);
    TEST_ASSERT_TRUE(reportHas(out.kb, 0x2C));
    f.key(keyid::Space, false);
}

void test_mode_switch_releases_held_keys() {
    Fixture f(2);
    f.router.collect(1000);
    f.key(kA, true);
    f.key(42, true);  // Ctrl
    auto out = f.router.collect(1004);
    TEST_ASSERT_TRUE(reportHas(out.kb, 0x04));
    TEST_ASSERT_EQUAL_UINT8(0x01, out.kb.modifiers);

    f.key(keyid::Fn, true);
    f.key(keyid::Space, true);  // -> Keyboard mode
    out = f.router.collect(1008);
    TEST_ASSERT_TRUE(out.kbDirty);
    TEST_ASSERT_EQUAL(0, reportKeyCount(out.kb));   // everything released
    TEST_ASSERT_EQUAL_UINT8(0, out.kb.modifiers);
    TEST_ASSERT_TRUE(out.msDirty);
    TEST_ASSERT_EQUAL_UINT8(0, out.ms.buttons);

    // Releasing the previously held keys is silent.
    f.key(kA, false);
    f.key(42, false);
    f.key(keyid::Space, false);
    f.key(keyid::Fn, false);
    out = f.router.collect(1012);
    TEST_ASSERT_FALSE(out.kbDirty);
}

// ---- 6KRO ----------------------------------------------------------------

void test_6kro_overflow_drops_newest() {
    Fixture f(0);
    f.router.collect(1000);
    const uint8_t seven[7] = {kQ, kW, kE, kR, kT, kY, kA};
    for (const auto id : seven) f.key(id, true);
    auto out = f.router.collect(1004);
    TEST_ASSERT_EQUAL(6, reportKeyCount(out.kb));
    TEST_ASSERT_FALSE(reportHas(out.kb, 0x04));    // 7th key ('a') dropped

    // Releasing the dropped key changes nothing.
    f.key(kA, false);
    out = f.router.collect(1008);
    TEST_ASSERT_FALSE(out.kbDirty);

    // Free a slot, a new press now fits.
    f.key(kQ, false);
    f.key(kI, true);
    out = f.router.collect(1012);
    TEST_ASSERT_TRUE(reportHas(out.kb, 0x0C));     // 'i'
    TEST_ASSERT_FALSE(reportHas(out.kb, 0x14));    // 'q' gone
}

// ---- suspension (menu, D11) ----------------------------------------------

void test_suspend_flushes_empty_and_mutes() {
    Fixture f(2);
    f.router.collect(1000);
    f.key(kA, true);
    f.router.collect(1004);

    f.router.setSuspended(true);
    auto out = f.router.collect(1008);
    TEST_ASSERT_TRUE(out.kbDirty);
    TEST_ASSERT_EQUAL(0, reportKeyCount(out.kb));
    TEST_ASSERT_EQUAL_UINT8(0, out.kb.modifiers);
    TEST_ASSERT_TRUE(out.msDirty);
    TEST_ASSERT_EQUAL_UINT8(0, out.ms.buttons);

    // While suspended nothing is emitted, but state is still tracked.
    f.key(kB, true);
    out = f.router.collect(1012);
    TEST_ASSERT_FALSE(out.kbDirty);
    TEST_ASSERT_FALSE(out.msDirty);

    // Resume: keys still held were menu input (e.g. the close key) and are
    // swallowed — never typed to the host, and their releases stay silent.
    f.router.setSuspended(false);
    out = f.router.collect(1016);
    TEST_ASSERT_TRUE(out.kbDirty);                  // forced all-released resync
    TEST_ASSERT_EQUAL(0, reportKeyCount(out.kb));
    f.key(kA, false);
    f.key(kB, false);
    out = f.router.collect(1020);
    TEST_ASSERT_FALSE(out.kbDirty);
}

// ---- Combo mode: Opt interception (simplified rule) ------------------------

void test_opt_combo_intercepted_and_swallowed() {
    Fixture f(2);
    f.router.collect(1000);
    f.key(keyid::Opt, true);
    auto out = f.router.collect(1004);
    TEST_ASSERT_FALSE(out.kbDirty);                 // Opt never reported while held

    f.key(keyid::Comma, true);                      // Opt+, = left button
    out = f.router.collect(1008);
    TEST_ASSERT_TRUE(out.msDirty);
    TEST_ASSERT_EQUAL_UINT8(0x01, out.ms.buttons);
    TEST_ASSERT_FALSE(out.kbDirty);                 // ',' not typed

    f.key(keyid::Comma, false);
    out = f.router.collect(1012);
    TEST_ASSERT_EQUAL_UINT8(0, out.ms.buttons);

    f.key(keyid::Opt, false);                       // combo fired -> fully swallowed
    out = f.router.collect(1016);
    TEST_ASSERT_FALSE(out.kbDirty);
    out = f.router.collect(1020);
    TEST_ASSERT_FALSE(out.kbDirty);
}

void test_opt_wheel_and_middle() {
    Fixture f(2);
    f.router.collect(1000);
    f.key(keyid::Opt, true);
    f.key(keyid::Semicolon, true);                  // Opt+; = wheel up
    auto out = f.router.collect(1004);
    TEST_ASSERT_TRUE(out.msDirty);
    TEST_ASSERT_EQUAL_INT8(1, out.ms.wheel);
    f.key(keyid::Semicolon, false);

    f.key(keyid::KeyM, true);                       // Opt+m = middle
    out = f.router.collect(1008);
    TEST_ASSERT_EQUAL_UINT8(0x04, out.ms.buttons);
    f.key(keyid::KeyM, false);
    f.key(keyid::Opt, false);
    f.router.collect(1012);
}

void test_opt_solo_tap_sends_gui_click() {
    Fixture f(2);
    f.router.collect(1000);
    f.key(keyid::Opt, true);
    f.router.collect(1100);
    f.key(keyid::Opt, false);                       // 100 ms solo tap
    auto out = f.router.collect(1104);
    TEST_ASSERT_TRUE(out.kbDirty);
    TEST_ASSERT_EQUAL_UINT8(0x08, out.kb.modifiers);  // GUI press
    out = f.router.collect(1108);
    TEST_ASSERT_TRUE(out.kbDirty);
    TEST_ASSERT_EQUAL_UINT8(0, out.kb.modifiers);     // GUI release
}

void test_opt_long_hold_no_tap() {
    Fixture f(2);
    f.router.collect(1000);
    f.key(keyid::Opt, true);
    f.router.collect(1400);
    f.key(keyid::Opt, false);                       // 400 ms > tap window
    auto out = f.router.collect(1404);
    TEST_ASSERT_FALSE(out.kbDirty);
}

void test_opt_with_other_key_no_tap_types_plain() {
    Fixture f(2);
    f.router.collect(1000);
    f.key(keyid::Opt, true);
    f.key(kA, true);                                // not a mouse combo key
    auto out = f.router.collect(1004);
    TEST_ASSERT_TRUE(out.kbDirty);
    TEST_ASSERT_TRUE(reportHas(out.kb, 0x04));
    TEST_ASSERT_EQUAL_UINT8(0, out.kb.modifiers);   // Opt swallowed (simplified rule)
    f.key(kA, false);
    f.router.collect(1008);
    f.key(keyid::Opt, false);                       // other key seen -> no tap
    out = f.router.collect(1012);
    TEST_ASSERT_EQUAL_UINT8(0, out.kb.modifiers);
}

// ---- Combo mode: typing freeze --------------------------------------------

void test_combo_typing_freeze_timing() {
    Fixture f(2);
    f.calibrateEngine();
    f.router.collect(1000);   // enables the engine -> engage re-zero
    f.settle();

    // Idle: cursor moves.
    f.tilt(0.35f);
    auto out = f.router.collect(1004);
    TEST_ASSERT_TRUE(out.msDirty);
    TEST_ASSERT_TRUE(out.ms.dx != 0);

    // Key held: frozen.
    f.key(kA, true);
    f.router.collect(1008);
    f.tilt(0.35f);
    out = f.router.collect(1012);
    TEST_ASSERT_EQUAL_INT8(0, out.ms.dx);

    // Released: still frozen for 300 ms.
    f.key(kA, false);
    f.router.collect(1100);
    f.tilt(0.35f);
    out = f.router.collect(1104);
    TEST_ASSERT_EQUAL_INT8(0, out.ms.dx);

    // Past the freeze tail: moving again (after the engage re-zero settles).
    f.router.collect(1450);   // re-enables the engine
    f.settle();
    f.tilt(0.35f);
    out = f.router.collect(1454);
    TEST_ASSERT_TRUE(out.ms.dx != 0);
}

// ---- Mouse mode (IMU source) -----------------------------------------------

void test_mouse_mode_keys_and_no_keyboard_reports() {
    Fixture f(1);
    f.router.collect(1000);

    f.key(kA, true);                    // clutch key: no keyboard report
    auto out = f.router.collect(1004);
    TEST_ASSERT_FALSE(out.kbDirty);
    f.key(kA, false);

    f.key(keyid::Comma, true);          // , = left
    out = f.router.collect(1008);
    TEST_ASSERT_EQUAL_UINT8(0x01, out.ms.buttons);
    TEST_ASSERT_FALSE(out.kbDirty);
    f.key(keyid::Comma, false);

    f.key(keyid::Slash, true);          // / = right
    out = f.router.collect(1012);
    TEST_ASSERT_EQUAL_UINT8(0x02, out.ms.buttons);
    f.key(keyid::Slash, false);

    f.key(keyid::KeyM, true);           // m = middle
    out = f.router.collect(1016);
    TEST_ASSERT_EQUAL_UINT8(0x04, out.ms.buttons);
    f.key(keyid::KeyM, false);

    f.key(keyid::Enter, true);          // Enter = left
    out = f.router.collect(1020);
    TEST_ASSERT_EQUAL_UINT8(0x01, out.ms.buttons);
    f.key(keyid::Enter, false);

    f.key(keyid::Semicolon, true);      // ; = wheel up
    out = f.router.collect(1024);
    TEST_ASSERT_EQUAL_INT8(1, out.ms.wheel);
    f.key(keyid::Semicolon, false);

    f.key(keyid::Dot, true);            // . = wheel down
    out = f.router.collect(1028);
    TEST_ASSERT_EQUAL_INT8(-1, out.ms.wheel);
    f.key(keyid::Dot, false);
    f.router.collect(1032);
}

void test_mouse_mode_clutch_hold_to_move() {
    Fixture f(1);   // clutchMode=0 -> mouse default = hold-to-move
    f.calibrateEngine();
    f.router.collect(1000);

    // No clutch key held: frozen.
    f.tilt(0.35f);
    auto out = f.router.collect(1004);
    TEST_ASSERT_EQUAL_INT8(0, out.ms.dx);
    TEST_ASSERT_FALSE(f.router.cursorMoveEnabled());

    // Clutch key held: moving (engage re-zeros at the current pose first).
    f.key(kA, true);
    f.router.collect(1008);             // enables the engine
    f.settle();
    f.tilt(0.35f);
    out = f.router.collect(1012);
    TEST_ASSERT_TRUE(out.ms.dx != 0);
    TEST_ASSERT_TRUE(f.router.cursorMoveEnabled());

    f.key(kA, false);
    f.router.collect(1016);
    f.tilt(0.35f);
    out = f.router.collect(1020);
    TEST_ASSERT_EQUAL_INT8(0, out.ms.dx);
}

void test_mouse_mode_always_on_clutch_setting() {
    Fixture f(1, 0, 3);   // clutchMode=3 always-on
    f.calibrateEngine();
    f.router.collect(1000);   // enables the engine -> engage re-zero
    f.settle();
    f.tilt(0.35f);
    auto out = f.router.collect(1004);
    TEST_ASSERT_TRUE(out.ms.dx != 0);
}

void test_mouse_mode_fn_other_ignored() {
    Fixture f(1);
    f.router.collect(1000);
    f.key(keyid::Fn, true);
    f.key(keyid::Comma, true);          // Fn+, in mouse mode: ignored
    auto out = f.router.collect(1004);
    TEST_ASSERT_EQUAL_UINT8(0, out.ms.buttons);
    TEST_ASSERT_FALSE(out.kbDirty);
    f.key(keyid::Comma, false);
    f.key(keyid::Fn, false);
}

void test_wheel_auto_repeat() {
    Fixture f(1);
    f.router.collect(1000);
    f.key(keyid::Semicolon, true);
    auto out = f.router.collect(1004);
    TEST_ASSERT_EQUAL_INT8(1, out.ms.wheel);       // immediate tick
    out = f.router.collect(1100);
    TEST_ASSERT_EQUAL_INT8(0, out.ms.wheel);       // repeat delay not elapsed
    out = f.router.collect(1350);
    TEST_ASSERT_EQUAL_INT8(1, out.ms.wheel);       // repeating now
    f.key(keyid::Semicolon, false);
    out = f.router.collect(1500);
    TEST_ASSERT_EQUAL_INT8(0, out.ms.wheel);       // stopped on release
}

// ---- Mouse mode (arrow-key source, D14) -------------------------------------

void test_arrow_source_movement_and_acceleration() {
    Fixture f(1, 1);
    f.router.collect(1000);
    f.key(keyid::Semicolon, true);      // up
    auto out = f.router.collect(1004);
    TEST_ASSERT_EQUAL_INT8(-3, out.ms.dy);         // base speed
    TEST_ASSERT_EQUAL_INT8(0, out.ms.dx);
    out = f.router.collect(2100);                  // held > 600ms: accelerating
    TEST_ASSERT_TRUE(out.ms.dy < -3);
    out = f.router.collect(2700);                  // ramp done: max speed
    TEST_ASSERT_EQUAL_INT8(-12, out.ms.dy);
    f.key(keyid::Semicolon, false);

    f.key(keyid::Slash, true);          // right
    out = f.router.collect(2704);
    TEST_ASSERT_EQUAL_INT8(3, out.ms.dx);
    f.key(keyid::Slash, false);
}

void test_arrow_source_buttons_and_wheel() {
    Fixture f(1, 1);
    f.router.collect(1000);
    f.key(keyid::KeyJ, true);           // j = left
    auto out = f.router.collect(1004);
    TEST_ASSERT_EQUAL_UINT8(0x01, out.ms.buttons);
    f.key(keyid::KeyJ, false);

    f.key(keyid::KeyK, true);           // k = right
    out = f.router.collect(1008);
    TEST_ASSERT_EQUAL_UINT8(0x02, out.ms.buttons);
    f.key(keyid::KeyK, false);

    f.key(keyid::KeyU, true);           // u = wheel up
    out = f.router.collect(1012);
    TEST_ASSERT_EQUAL_INT8(1, out.ms.wheel);
    f.key(keyid::KeyU, false);

    f.key(keyid::KeyN, true);           // n = wheel down
    out = f.router.collect(1016);
    TEST_ASSERT_EQUAL_INT8(-1, out.ms.wheel);
    f.key(keyid::KeyN, false);

    f.key(keyid::Enter, true);          // Enter = left
    out = f.router.collect(1020);
    TEST_ASSERT_EQUAL_UINT8(0x01, out.ms.buttons);
    f.key(keyid::Enter, false);

    // 'm' has no action on the arrow source.
    f.key(keyid::KeyM, true);
    out = f.router.collect(1024);
    TEST_ASSERT_EQUAL_UINT8(0, out.ms.buttons);
    f.key(keyid::KeyM, false);
}

void test_forced_arrow_source_on_imu_failure() {
    Fixture f(1, 0);        // user configured IMU...
    f.router.forceArrowSource(true);    // ...but IMU init failed (D14)
    TEST_ASSERT_TRUE(f.router.arrowSourceActive());
    f.router.collect(1000);
    f.key(keyid::Comma, true);          // arrow-source left movement, not a button
    auto out = f.router.collect(1004);
    TEST_ASSERT_EQUAL_INT8(-3, out.ms.dx);
    TEST_ASSERT_EQUAL_UINT8(0, out.ms.buttons);
    f.key(keyid::Comma, false);
}

// ---- BtnA -------------------------------------------------------------------

void test_btna_short_press_clicks() {
    Fixture f(2);
    f.router.collect(1000);
    f.router.onButtonA(true);
    f.router.collect(1100);
    f.router.onButtonA(false);          // 100 ms short press
    auto out = f.router.collect(1104);
    TEST_ASSERT_TRUE(out.msDirty);
    TEST_ASSERT_EQUAL_UINT8(0x01, out.ms.buttons);   // click press...
    out = f.router.collect(1108);
    TEST_ASSERT_TRUE(out.msDirty);
    TEST_ASSERT_EQUAL_UINT8(0, out.ms.buttons);      // ...and release
}

void test_btna_long_press_no_click() {
    Fixture f(2);
    f.router.collect(1000);
    f.router.onButtonA(true);
    f.router.collect(1900);
    f.router.onButtonA(false);          // 900 ms: menu gesture, not a click
    auto out = f.router.collect(1904);
    TEST_ASSERT_FALSE(out.msDirty);
}

// ---- send retry -------------------------------------------------------------

void test_keep_kb_dirty_retries() {
    Fixture f(0);
    f.router.collect(1000);
    f.key(kA, true);
    auto out = f.router.collect(1004);
    TEST_ASSERT_TRUE(out.kbDirty);
    f.router.keepKbDirty();             // transport send failed
    out = f.router.collect(1008);
    TEST_ASSERT_TRUE(out.kbDirty);      // same report offered again
    TEST_ASSERT_TRUE(reportHas(out.kb, 0x04));
    out = f.router.collect(1012);
    TEST_ASSERT_FALSE(out.kbDirty);     // sent, no more retries
    f.key(kA, false);
}

} // namespace

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_keyboard_mode_plain_and_fn_layer);
    RUN_TEST(test_keyboard_mode_modifiers);
    RUN_TEST(test_keyboard_mode_no_mouse_actions);
    RUN_TEST(test_steady_tilt_has_even_hid_steps);
    RUN_TEST(test_auto_voice_uses_only_one_host_shortcut);
    RUN_TEST(test_auto_host_cycle_is_local_and_disconnect_cancels_retry);
    RUN_TEST(test_dictation_shortcuts_once_per_press);
    RUN_TEST(test_android_consumer_press_release_and_retry);
    RUN_TEST(test_android_does_not_replay_failed_press_after_key_up);
    RUN_TEST(test_usb_mic_without_shortcut_stops_on_either_key);
    RUN_TEST(test_dictation_off_invalid_or_mouse);
    RUN_TEST(test_dictation_never_combines_with_other_keys);
    RUN_TEST(test_dictation_retry_and_isolated_release);
    RUN_TEST(test_dictation_cancel_on_release_after_failed_send);
    RUN_TEST(test_dictation_mode_switch_and_menu_cancel);
    RUN_TEST(test_fn_space_cycles_without_leaking_space);
    RUN_TEST(test_mode_switch_releases_held_keys);
    RUN_TEST(test_6kro_overflow_drops_newest);
    RUN_TEST(test_suspend_flushes_empty_and_mutes);
    RUN_TEST(test_opt_combo_intercepted_and_swallowed);
    RUN_TEST(test_opt_wheel_and_middle);
    RUN_TEST(test_opt_solo_tap_sends_gui_click);
    RUN_TEST(test_opt_long_hold_no_tap);
    RUN_TEST(test_opt_with_other_key_no_tap_types_plain);
    RUN_TEST(test_combo_typing_freeze_timing);
    RUN_TEST(test_mouse_mode_keys_and_no_keyboard_reports);
    RUN_TEST(test_mouse_mode_clutch_hold_to_move);
    RUN_TEST(test_mouse_mode_always_on_clutch_setting);
    RUN_TEST(test_mouse_mode_fn_other_ignored);
    RUN_TEST(test_wheel_auto_repeat);
    RUN_TEST(test_arrow_source_movement_and_acceleration);
    RUN_TEST(test_arrow_source_buttons_and_wheel);
    RUN_TEST(test_forced_arrow_source_on_imu_failure);
    RUN_TEST(test_btna_short_press_clicks);
    RUN_TEST(test_btna_long_press_no_click);
    RUN_TEST(test_keep_kb_dirty_retries);
    return UNITY_END();
}
