#include "menu.h"

#include <cstdio>
#include <cstring>

#include "../core/keymap.h"

namespace {
constexpr uint16_t kBg     = 0x0000;
constexpr uint16_t kText   = 0xFFFF;
constexpr uint16_t kDim    = 0x8410;
constexpr uint16_t kSelBg  = 0x0339;  // selection blue
constexpr uint16_t kWarn   = 0xFD20;

constexpr const char* kFirmwareVersion = "1.1.0";

const char* kItemLabels[] = {
    "Transport", "BLE host slot", "Clear pairing", "Sensitivity",
    "Clutch mode", "Cursor source", "Recalibrate tilt", "Brightness",
    "Device name", "About",
};

// Device name presets (free-text editing is out of scope for v1; the TF-card
// file can hold any name).
const char* kNamePresets[] = {"Cardputer-Keyboard-Mouse", "Cardputer-KBM", "M5Cardputer HID"};
constexpr uint8_t kNamePresetCount = 3;

const char* kClutchNames[] = {"default", "hold-to-move", "hold-to-freeze", "always-on"};
}

void Menu::open() {
    open_ = true;
    dirty_ = true;
    view_ = View::List;
    sel_ = 0;
}

void Menu::close() {
    open_ = false;
    dirty_ = false;
}

void Menu::handleKey(uint8_t keyId) {
    if (!open_) return;
    dirty_ = true;

    const bool back = (keyId == keyid::Backtick || keyId == keyid::Backspace);

    switch (view_) {
        case View::ConfirmTransport:
            if (keyId == keyid::Enter) {
                host_.onTransportChange(settings_.transport == 0 ? 1 : 0);  // reboots
            } else if (back) {
                view_ = View::List;
            }
            return;
        case View::ConfirmClear:
            if (keyId == keyid::Enter) {
                host_.onClearBonds();
                view_ = View::List;
            } else if (back) {
                view_ = View::List;
            }
            return;
        case View::About:
            view_ = View::List;  // any handled key returns
            return;
        case View::List:
            break;
    }

    if (keyId == keyid::Semicolon) {
        sel_ = (sel_ + ItemCount - 1) % ItemCount;
    } else if (keyId == keyid::Dot) {
        sel_ = (sel_ + 1) % ItemCount;
    } else if (keyId == keyid::Enter) {
        activate();
    } else if (back) {
        close();
    } else {
        dirty_ = false;  // ignored key
    }
}

void Menu::activate() {
    switch (sel_) {
        case ItTransport:
            view_ = View::ConfirmTransport;
            break;
        case ItSlot:
            settings_.bleSlot = (settings_.bleSlot + 1) % 3;
            host_.onSlotChange(settings_.bleSlot);
            break;
        case ItClearBonds:
            view_ = View::ConfirmClear;
            break;
        case ItSens:
            settings_.sensLevel = settings_.sensLevel >= 5 ? 1 : settings_.sensLevel + 1;
            host_.onSettingsChanged();
            break;
        case ItClutch:
            settings_.clutchMode = (settings_.clutchMode + 1) % 4;
            host_.onSettingsChanged();
            break;
        case ItCursor:
            settings_.cursorSource = settings_.cursorSource == 0 ? 1 : 0;
            host_.onSettingsChanged();
            break;
        case ItRecal:
            host_.onRecalibrate();
            close();  // status screen shows the calibration progress
            break;
        case ItBright:
            // 20 -> 40 -> ... -> 100 -> 20; hand-edited off-step values snap
            // to the next multiple of 20. Applied immediately by the host.
            settings_.brightness = settings_.brightness >= 100
                ? 20
                : static_cast<uint8_t>(settings_.brightness / 20 * 20 + 20);
            host_.onSettingsChanged();
            break;
        case ItName: {
            // Cycle presets: find the current one (default to the first).
            uint8_t next = 0;
            for (uint8_t i = 0; i < kNamePresetCount; ++i) {
                if (strcmp(settings_.bleName, kNamePresets[i]) == 0) {
                    next = (i + 1) % kNamePresetCount;
                    break;
                }
            }
            snprintf(settings_.bleName, sizeof(settings_.bleName), "%s", kNamePresets[next]);
            host_.onSettingsChanged();
            break;
        }
        case ItAbout:
            view_ = View::About;
            break;
        default:
            break;
    }
}

void Menu::formatValue(uint8_t item, char* buf, unsigned cap) const {
    switch (item) {
        case ItTransport: snprintf(buf, cap, "%s", settings_.transport == 1 ? "USB" : "BLE"); break;
        case ItSlot:      snprintf(buf, cap, "%u", settings_.bleSlot + 1); break;
        case ItSens:      snprintf(buf, cap, "%u", settings_.sensLevel); break;
        case ItClutch:    snprintf(buf, cap, "%s", kClutchNames[settings_.clutchMode <= 3 ? settings_.clutchMode : 0]); break;
        case ItCursor:    snprintf(buf, cap, "%s", settings_.cursorSource == 0 ? "IMU" : "arrows"); break;
        case ItBright:    snprintf(buf, cap, "%u%%", settings_.brightness); break;
        case ItName:      snprintf(buf, cap, "%.14s", settings_.bleName); break;
        default:          buf[0] = '\0'; break;
    }
}

void Menu::draw(IDisplay& d) {
    if (!open_ || !dirty_) return;
    dirty_ = false;

    d.clear(kBg);

    if (view_ == View::ConfirmTransport) {
        d.drawText(8, 20, "Switch transport?", kText, 2);
        char buf[40];
        snprintf(buf, sizeof(buf), "%s -> %s", settings_.transport == 1 ? "USB" : "BLE",
                 settings_.transport == 1 ? "BLE" : "USB");
        d.drawText(8, 52, buf, kWarn, 2);
        d.drawText(8, 90, "Saves and reboots the device.", kDim, 1);
        d.drawText(8, 112, "Enter = yes    ` / BS = cancel", kText, 1);
        d.flush();
        return;
    }
    if (view_ == View::ConfirmClear) {
        d.drawText(8, 20, "Clear pairing?", kText, 2);
        d.drawText(8, 52, "Removes bonds of ALL 3 slots", kWarn, 1);
        d.drawText(8, 66, "(NimBLE stores them together).", kWarn, 1);
        d.drawText(8, 112, "Enter = yes    ` / BS = cancel", kText, 1);
        d.flush();
        return;
    }
    if (view_ == View::About) {
        d.drawText(8, 16, "Cardputer-Keyboard-Mouse", kText, 1);
        char buf[40];
        snprintf(buf, sizeof(buf), "Version: %s", kFirmwareVersion);
        d.drawText(8, 34, buf, kDim, 1);
        snprintf(buf, sizeof(buf), "Settings backend: %s", host_.backendName());
        d.drawText(8, 48, buf, kDim, 1);
        d.drawText(8, 62, "USB/BLE emergency keyboard+mouse", kDim, 1);
        d.drawText(8, 76, "for M5Stack Cardputer Adv", kDim, 1);
        // Repo URL: too long for one 240 px line at size 1, split after the user.
        d.drawText(8, 90, "github.com/jayden-sudo/", kDim, 1);
        d.drawText(8, 100, "    Cardputer-Keyboard-Mouse", kDim, 1);
        d.drawText(8, 112, "any key = back", kText, 1);
        d.flush();
        return;
    }

    // List view.
    d.fillRect(0, 0, d.width(), 14, kSelBg);
    d.drawText(4, 3, "SETTINGS   ;/. move  Enter  `/BS back", kText, 1);

    const int rowH = 11;  // 10 rows + header must fit the 135 px panel
    char val[24];
    for (uint8_t i = 0; i < ItemCount; ++i) {
        const int y = 16 + i * rowH;
        if (i == sel_) d.fillRect(0, y - 1, d.width(), rowH, kSelBg);
        d.drawText(6, y + 1, kItemLabels[i], kText, 1);
        formatValue(i, val, sizeof(val));
        d.drawText(150, y + 1, val, i == sel_ ? kText : kDim, 1);
    }
    d.flush();
}
