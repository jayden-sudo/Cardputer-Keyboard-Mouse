#pragma once

#include <cstdint>

namespace voice {
// The numeric values are part of settings.txt.
enum Profile : uint8_t { Off, Windows, Mac, ChromeOS, Android, Auto };

// Only observe completed USB string descriptor requests. These lengths are
// hints, not host IDs. Android shares the Linux USB stack's 255-byte pattern.
class UsbHints {
public:
    void observe(uint16_t length) {
        if (count_ >= 16) return;
        ++count_;
        if (length == 255) ++full_;
        if (length == 4) ++four_;
        if (length == 2) ++two_;
    }

    Profile guess() const {
        if (two_ >= 2 && full_ && count_ >= 5) return Mac;
        if (four_ && full_ >= 2 && two_ < 2) return Windows;
        if (full_ >= 3 && full_ == count_) return Android;
        return Off;
    }

private:
    uint8_t count_ = 0, full_ = 0, four_ = 0, two_ = 0;
};

inline uint8_t nextHost(uint8_t current) {
    switch (current) {
        case Windows: return Mac;
        case Mac: return Android;
        case Android: return Off;
        default: return Windows;
    }
}
} // namespace voice
