#pragma once
#include <cstddef>
#include <cstdint>
#include "dictation.h"

enum class Language : uint8_t { English, Simplified, Traditional, French, Italian, Portuguese, Count };
const char* languageCode(Language language);

#define CARDPILOT_NAME "CardPilot"
inline constexpr const char* kNamePresets[] = {
    CARDPILOT_NAME, CARDPILOT_NAME " KBM", CARDPILOT_NAME " HID"
};

// Persisted user settings (guide §5.6). Plain "key=value\n" text so users can
// hand-edit the file on the TF card; no JSON library in core.
struct Settings {
    uint8_t version      = 1;
    uint8_t transport    = 0;   // 0=BLE, 1=USB (D1: manual switch, reboot applies)
    uint8_t inputMode    = 2;   // last InputMode, default Combo (D2)
    uint8_t sensLevel    = 3;   // 1..5
    uint8_t clutchMode   = 0;   // 0=mode-default, 1=hold-to-move, 2=hold-to-freeze, 3=always-on
    uint8_t cursorSource = 0;   // 0=IMU air-mouse, 1=arrow keys (FR-13 / D14)
    uint8_t bleSlot      = 0;   // 0..2
    uint8_t brightness   = 80;  // screen backlight percent, 20..100 (menu steps by 20)
    uint8_t orientation  = 0;   // landscape: 0=auto, 1=normal, 2=flipped
    uint8_t dictation    = voice::Off;
    uint8_t bleVoice[3]  = {};  // Auto mode, chosen with Fn+C per BLE slot
    uint8_t usbMic       = 0;   // opt-in USB Audio capture while holding Fn+V
    Language language    = Language::English;
    char    bleName[32]  = CARDPILOT_NAME;

    // Serialize as key=value lines. Returns bytes written (excluding the NUL
    // terminator), or 0 if cap is too small.
    size_t toText(char* buf, size_t cap) const;

    // Tolerant parse: resets to defaults first, unknown keys are ignored,
    // out-of-range values keep the default. Returns true if at least one
    // recognized key was applied.
    bool fromText(const char* buf);
};
