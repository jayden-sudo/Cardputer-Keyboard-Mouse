#include <unity.h>

#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "../../src/core/settings.h"

void setUp() {}
void tearDown() {}

namespace {

void test_roundtrip() {
    Settings s;
    s.transport = 1;
    s.inputMode = 0;
    s.sensLevel = 5;
    s.clutchMode = 2;
    s.cursorSource = 1;
    s.bleSlot = 2;
    s.brightness = 40;
    s.orientation = 2;
    s.dictation = 2;
    strcpy(s.bleName, "MyDeck");

    char buf[256];
    const size_t n = s.toText(buf, sizeof(buf));
    TEST_ASSERT_TRUE(n > 0);
    TEST_ASSERT_EQUAL(n, strlen(buf));

    Settings r;
    TEST_ASSERT_TRUE(r.fromText(buf));
    TEST_ASSERT_EQUAL_UINT8(s.version, r.version);
    TEST_ASSERT_EQUAL_UINT8(1, r.transport);
    TEST_ASSERT_EQUAL_UINT8(0, r.inputMode);
    TEST_ASSERT_EQUAL_UINT8(5, r.sensLevel);
    TEST_ASSERT_EQUAL_UINT8(2, r.clutchMode);
    TEST_ASSERT_EQUAL_UINT8(1, r.cursorSource);
    TEST_ASSERT_EQUAL_UINT8(2, r.bleSlot);
    TEST_ASSERT_EQUAL_UINT8(40, r.brightness);
    TEST_ASSERT_EQUAL_UINT8(2, r.orientation);
    TEST_ASSERT_EQUAL_UINT8(2, r.dictation);
    TEST_ASSERT_EQUAL_STRING("MyDeck", r.bleName);
}

void test_dictation_legacy_range_and_capacity() {
    Settings s;
    TEST_ASSERT_EQUAL_UINT8(0, s.dictation);
    TEST_ASSERT_TRUE(s.fromText("dictation=1\r\n"));
    TEST_ASSERT_EQUAL_UINT8(1, s.dictation);
    TEST_ASSERT_TRUE(s.fromText("version=1\ntransport=1\n"));
    TEST_ASSERT_EQUAL_UINT8(0, s.dictation);
    for (const char* line : {"dictation=-1", "dictation=6", "usb_mic=2", "dictation=x", "dictation=",
                             "ble_voice=123", "ble_voice=10", "ble_voice=0112"}) {
        TEST_ASSERT_FALSE(s.fromText(line));
        TEST_ASSERT_EQUAL_UINT8(0, s.dictation);
    }
    TEST_ASSERT_TRUE(s.fromText("dictation=0"));
    TEST_ASSERT_TRUE(s.fromText("dictation=5\nusb_mic=1\nble_voice=124"));
    s.version = 255;
    s.brightness = 100;
    s.language = Language::Simplified;
    memset(s.bleName, 'x', sizeof(s.bleName) - 1);
    char buf[256];
    TEST_ASSERT_TRUE(s.toText(buf, sizeof(buf)) > 0);
    Settings restored;
    TEST_ASSERT_TRUE(restored.fromText(buf));
    TEST_ASSERT_EQUAL_UINT8(voice::Auto, restored.dictation);
    TEST_ASSERT_EQUAL_UINT8(voice::Windows, restored.bleVoice[0]);
    TEST_ASSERT_EQUAL_UINT8(voice::Mac, restored.bleVoice[1]);
    TEST_ASSERT_EQUAL_UINT8(voice::Android, restored.bleVoice[2]);
    TEST_ASSERT_EQUAL_UINT8(1, restored.usbMic);
    TEST_ASSERT_EQUAL_STRING(s.bleName, restored.bleName);
}

void test_language_and_legacy_settings() {
    Settings s;
    char buf[256];
    for (const char* code : {"en", "zh-CN", "zh-TW", "fr", "it", "pt"}) {
        snprintf(buf, sizeof(buf), "language=%s\r\n", code);
        TEST_ASSERT_TRUE(s.fromText(buf));
        TEST_ASSERT_EQUAL_STRING(code, languageCode(s.language));
        TEST_ASSERT_TRUE(s.toText(buf, sizeof(buf)) > 0);
        Settings restored;
        TEST_ASSERT_TRUE(restored.fromText(buf));
        TEST_ASSERT_EQUAL_STRING(code, languageCode(restored.language));
    }
    TEST_ASSERT_TRUE(s.fromText("transport=1\n"));
    TEST_ASSERT_EQUAL_UINT8(0, s.orientation);
    TEST_ASSERT_EQUAL_STRING("en", languageCode(s.language));
    TEST_ASSERT_TRUE(s.fromText("language=unknown\ntransport=1\n"));
    TEST_ASSERT_EQUAL_STRING("en", languageCode(s.language));
    TEST_ASSERT_EQUAL_UINT8(1, s.transport);
}

void test_legacy_ble_names() {
    Settings s;
    TEST_ASSERT_TRUE(s.fromText("ble_name=Cardputer-Keyboard-Mouse\r\nble_slot=2\n"));
    TEST_ASSERT_EQUAL_STRING("CardPilot", s.bleName);
    TEST_ASSERT_EQUAL_UINT8(2, s.bleSlot);
    TEST_ASSERT_TRUE(s.fromText("ble_name=Cardputer-KBM"));
    TEST_ASSERT_EQUAL_STRING("CardPilot KBM", s.bleName);
    TEST_ASSERT_TRUE(s.fromText("ble_name=M5Cardputer HID"));
    TEST_ASSERT_EQUAL_STRING("CardPilot HID", s.bleName);
    TEST_ASSERT_TRUE(s.fromText("ble_name=Cardputer-KBM-Office"));
    TEST_ASSERT_EQUAL_STRING("Cardputer-KBM-Office", s.bleName);
}

void test_brightness_range() {
    Settings s;
    TEST_ASSERT_EQUAL_UINT8(80, s.brightness);  // default
    // Out-of-range values keep the default; in-range values apply.
    s.fromText("brightness=10\n");
    TEST_ASSERT_EQUAL_UINT8(80, s.brightness);
    s.fromText("brightness=150\n");
    TEST_ASSERT_EQUAL_UINT8(80, s.brightness);
    s.fromText("brightness=20\n");
    TEST_ASSERT_EQUAL_UINT8(20, s.brightness);
    s.fromText("brightness=100\n");
    TEST_ASSERT_EQUAL_UINT8(100, s.brightness);
}

void test_tiny_buffer_returns_zero() {
    Settings s;
    char buf[8];
    TEST_ASSERT_EQUAL(0, static_cast<int>(s.toText(buf, sizeof(buf))));
}

void test_garbage_input() {
    Settings s;
    TEST_ASSERT_FALSE(s.fromText("total garbage, no keys at all"));
    // Everything stays at defaults.
    TEST_ASSERT_EQUAL_UINT8(0, s.transport);
    TEST_ASSERT_EQUAL_UINT8(2, s.inputMode);
    TEST_ASSERT_EQUAL_UINT8(3, s.sensLevel);
    TEST_ASSERT_EQUAL_STRING("CardPilot", s.bleName);

    TEST_ASSERT_FALSE(s.fromText(""));
    TEST_ASSERT_FALSE(s.fromText(nullptr));
}

void test_unknown_keys_ignored() {
    Settings s;
    TEST_ASSERT_TRUE(s.fromText("bogus=42\ntransport=1\nfuture_option=yes\n"));
    TEST_ASSERT_EQUAL_UINT8(1, s.transport);
    TEST_ASSERT_EQUAL_UINT8(2, s.inputMode);  // untouched default
}

void test_bad_values_fall_back_to_defaults() {
    Settings s;
    TEST_ASSERT_TRUE(s.fromText(
        "transport=9\n"        // out of range
        "input_mode=abc\n"     // not a number
        "sens_level=0\n"       // out of range (1..5)
        "clutch_mode=2\n"      // valid
        "ble_slot=-1\n"        // out of range
        "orientation=3\n"
        "ble_name=\n"));       // empty -> keep default
    TEST_ASSERT_EQUAL_UINT8(0, s.transport);
    TEST_ASSERT_EQUAL_UINT8(2, s.inputMode);
    TEST_ASSERT_EQUAL_UINT8(3, s.sensLevel);
    TEST_ASSERT_EQUAL_UINT8(2, s.clutchMode);
    TEST_ASSERT_EQUAL_UINT8(0, s.bleSlot);
    TEST_ASSERT_EQUAL_UINT8(0, s.orientation);
    TEST_ASSERT_EQUAL_STRING("CardPilot", s.bleName);
}

void test_version_field_tolerant() {
    Settings s;
    TEST_ASSERT_TRUE(s.fromText("version=7\nsens_level=4\n"));
    TEST_ASSERT_EQUAL_UINT8(7, s.version);   // future version accepted, values still parsed
    TEST_ASSERT_EQUAL_UINT8(4, s.sensLevel);
}

void test_crlf_and_spaces() {
    Settings s;
    TEST_ASSERT_TRUE(s.fromText("transport=1\r\nble_slot=2\r\n"));
    TEST_ASSERT_EQUAL_UINT8(1, s.transport);
    TEST_ASSERT_EQUAL_UINT8(2, s.bleSlot);
}

void test_name_too_long_rejected() {
    Settings s;
    char line[128] = "ble_name=";
    for (int i = 0; i < 40; ++i) strcat(line, "x");
    strcat(line, "\n");
    s.fromText(line);
    TEST_ASSERT_EQUAL_STRING("CardPilot", s.bleName);
}

} // namespace

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_roundtrip);
    RUN_TEST(test_dictation_legacy_range_and_capacity);
    RUN_TEST(test_brightness_range);
    RUN_TEST(test_language_and_legacy_settings);
    RUN_TEST(test_legacy_ble_names);
    RUN_TEST(test_tiny_buffer_returns_zero);
    RUN_TEST(test_garbage_input);
    RUN_TEST(test_unknown_keys_ignored);
    RUN_TEST(test_bad_values_fall_back_to_defaults);
    RUN_TEST(test_version_field_tolerant);
    RUN_TEST(test_crlf_and_spaces);
    RUN_TEST(test_name_too_long_rejected);
    return UNITY_END();
}
