// Full two-layer table assertion against Appendix A of the development guide.
#include <unity.h>

#include <cstdio>

#include "../../src/core/keymap.h"

void setUp() {}
void tearDown() {}

namespace {

// Expected tables transcribed independently from Appendix A.
// Encoding for expectations: {cls, code}.
struct Exp { KeyClass cls; uint8_t code; };

constexpr Exp N(uint8_t usage) { return {KeyClass::HidKey, usage}; }
constexpr Exp M(uint8_t mask)  { return {KeyClass::Modifier, mask}; }
constexpr Exp FN()             { return {KeyClass::FnLayer, 0}; }
constexpr Exp NONE()           { return {KeyClass::None, 0}; }

const Exp kNormalExp[56] = {
    // Row 0: ` 1 2 3 4 5 6 7 8 9 0 - = BS
    N(0x35), N(0x1E), N(0x1F), N(0x20), N(0x21), N(0x22), N(0x23),
    N(0x24), N(0x25), N(0x26), N(0x27), N(0x2D), N(0x2E), N(0x2A),
    // Row 1: Tab q w e r t y u i o p [ ] backslash
    N(0x2B), N(0x14), N(0x1A), N(0x08), N(0x15), N(0x17), N(0x1C),
    N(0x18), N(0x0C), N(0x12), N(0x13), N(0x2F), N(0x30), N(0x31),
    // Row 2: Fn Shift a s d f g h j k l ; ' Enter
    FN(), M(0x02), N(0x04), N(0x16), N(0x07), N(0x09), N(0x0A),
    N(0x0B), N(0x0D), N(0x0E), N(0x0F), N(0x33), N(0x34), N(0x28),
    // Row 3: Ctrl Opt Alt z x c v b n m , . / Space
    M(0x01), M(0x08), M(0x04), N(0x1D), N(0x1B), N(0x06), N(0x19),
    N(0x05), N(0x11), N(0x10), N(0x36), N(0x37), N(0x38), N(0x2C),
};

const Exp kFnExp[56] = {
    // Row 0: Esc F1..F12 Del
    N(0x29), N(0x3A), N(0x3B), N(0x3C), N(0x3D), N(0x3E), N(0x3F),
    N(0x40), N(0x41), N(0x42), N(0x43), N(0x44), N(0x45), N(0x4C),
    // Row 1: e=End, u=PgUp, i=Ins, p=PrtSc, rest none
    NONE(), NONE(), NONE(), N(0x4D), NONE(), NONE(), NONE(),
    N(0x4B), N(0x49), NONE(), N(0x46), NONE(), NONE(), NONE(),
    // Row 2: Fn/Shift keep role; a=Caps, d=PgDn, h=Home, ;=Up
    FN(), M(0x02), N(0x39), NONE(), N(0x4E), NONE(), NONE(),
    N(0x4A), NONE(), NONE(), NONE(), N(0x52), NONE(), NONE(),
    // Row 3: modifiers keep role; ,=Left .=Down /=Right; Space local (None)
    M(0x01), M(0x08), M(0x04), NONE(), NONE(), NONE(), NONE(),
    NONE(), NONE(), NONE(), N(0x50), N(0x51), N(0x4F), NONE(),
};

void assertAction(uint8_t keyId, bool fn, const Exp& e) {
    const KeyAction a = lookup(keyId, fn);
    char msg[64];
    snprintf(msg, sizeof(msg), "keyId=%u fn=%d", keyId, fn ? 1 : 0);
    TEST_ASSERT_EQUAL_MESSAGE(static_cast<int>(e.cls), static_cast<int>(a.cls), msg);
    if (e.cls == KeyClass::HidKey || e.cls == KeyClass::Modifier) {
        TEST_ASSERT_EQUAL_UINT8_MESSAGE(e.code, a.code, msg);
    }
}

void test_normal_layer_full_table() {
    for (uint8_t id = 0; id < 56; ++id) assertAction(id, false, kNormalExp[id]);
}

void test_fn_layer_full_table() {
    for (uint8_t id = 0; id < 56; ++id) assertAction(id, true, kFnExp[id]);
}

void test_modifier_bitmasks() {
    TEST_ASSERT_EQUAL_UINT8(0x01, lookup(42, false).code);  // Ctrl -> LCtrl
    TEST_ASSERT_EQUAL_UINT8(0x02, lookup(29, false).code);  // Shift -> LShift
    TEST_ASSERT_EQUAL_UINT8(0x04, lookup(44, false).code);  // Alt -> LAlt
    TEST_ASSERT_EQUAL_UINT8(0x08, lookup(43, false).code);  // Opt -> LGui
}

void test_out_of_range_key() {
    TEST_ASSERT_EQUAL(static_cast<int>(KeyClass::None), static_cast<int>(lookup(56, false).cls));
    TEST_ASSERT_EQUAL(static_cast<int>(KeyClass::None), static_cast<int>(lookup(255, true).cls));
}

void test_keyid_constants_match_table() {
    TEST_ASSERT_EQUAL(static_cast<int>(KeyClass::FnLayer), static_cast<int>(lookup(keyid::Fn, false).cls));
    TEST_ASSERT_EQUAL_UINT8(0x2C, lookup(keyid::Space, false).code);   // Space
    TEST_ASSERT_EQUAL_UINT8(0x28, lookup(keyid::Enter, false).code);   // Enter
    TEST_ASSERT_EQUAL_UINT8(0x10, lookup(keyid::KeyM, false).code);    // m
    TEST_ASSERT_EQUAL_UINT8(0x36, lookup(keyid::Comma, false).code);   // ,
    TEST_ASSERT_EQUAL_UINT8(0x37, lookup(keyid::Dot, false).code);     // .
    TEST_ASSERT_EQUAL_UINT8(0x38, lookup(keyid::Slash, false).code);   // /
    TEST_ASSERT_EQUAL_UINT8(0x33, lookup(keyid::Semicolon, false).code);
    TEST_ASSERT_EQUAL_UINT8(0x08, lookup(keyid::Opt, false).code);     // LGui mask
}

} // namespace

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_normal_layer_full_table);
    RUN_TEST(test_fn_layer_full_table);
    RUN_TEST(test_modifier_bitmasks);
    RUN_TEST(test_out_of_range_key);
    RUN_TEST(test_keyid_constants_match_table);
    return UNITY_END();
}
