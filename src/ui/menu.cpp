#include "menu.h"
#include "translations.h"

#include <cstdio>
#include <cstring>

#include "../core/keymap.h"

namespace {
constexpr uint16_t kBg     = 0x0000;
constexpr uint16_t kText   = 0xFFFF;
constexpr uint16_t kDim    = 0x8410;
constexpr uint16_t kSelBg  = 0x0339;  // selection blue
constexpr uint16_t kWarn   = 0xFD20;

#ifdef CARDPUTER_VERSION
#define STRINGIFY_IMPL(x) #x
#define STRINGIFY(x) STRINGIFY_IMPL(x)
constexpr const char* kFirmwareVersion = STRINGIFY(CARDPUTER_VERSION);
#else
constexpr const char* kFirmwareVersion = "dev";
#endif

// Device name presets (free-text editing is out of scope for v1; the TF-card
// file can hold any name).
const char* kNamePresets[] = {"Cardputer-Keyboard-Mouse", "Cardputer-KBM", "M5Cardputer HID"};
constexpr uint8_t kNamePresetCount = 3;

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
    const bool back = (keyId == keyid::Backtick || keyId == keyid::Backspace);
    if (view_ == View::List && !back && keyId != keyid::Semicolon &&
        keyId != keyid::Dot && keyId != keyid::Enter) return;
    dirty_ = true;

    switch (view_) {
        case View::ConfirmTransport:
            if (keyId == keyid::Enter) {
                host_.onTransportChange(settings_.transport == 0 ? 1 : 0);  // reboots
            } else if (back) {
                view_ = View::List;
            }
            return;
        case View::ConfirmClear:
            if (settings_.transport == 1) {
                view_ = View::List;
            } else if (keyId == keyid::Enter) {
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
    }
}

void Menu::activate() {
    switch (sel_) {
        case ItTransport:
            view_ = View::ConfirmTransport;
            break;
        case ItLanguage:
            settings_.language = static_cast<Language>(
                (static_cast<unsigned>(settings_.language) + 1) % static_cast<unsigned>(Language::Count));
            host_.onSettingsChanged();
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
        case ItOrientation:
            settings_.orientation = (settings_.orientation + 1) % 3;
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
        case ItLanguage:  snprintf(buf, cap, "%s", ui::languageName(settings_.language)); break;
        case ItSlot:      snprintf(buf, cap, "%u", settings_.bleSlot + 1); break;
        case ItSens:      snprintf(buf, cap, "%u", settings_.sensLevel); break;
        case ItClutch:    snprintf(buf, cap, "%s", ui::clutch[settings_.clutchMode <= 3 ? settings_.clutchMode : 0](settings_.language)); break;
        case ItCursor:    snprintf(buf, cap, "%s", settings_.cursorSource == 0 ? "IMU" : ui::arrows(settings_.language)); break;
        case ItBright:    snprintf(buf, cap, "%u%%", settings_.brightness); break;
        case ItOrientation: snprintf(buf, cap, "%s", ui::orientations[settings_.orientation](settings_.language)); break;
        case ItName:      snprintf(buf, cap, "%.14s", settings_.bleName); break;
        default:          buf[0] = '\0'; break;
    }
}

void Menu::draw(IDisplay& d) {
    if (!open_ || !dirty_) return;
    dirty_ = false;

    const auto lang = settings_.language;
    d.setLanguage(lang);
    d.clear(kBg);
    char buf[64];

    if (view_ == View::ConfirmTransport) {
        d.drawText(8, 12, ui::change(lang), kText, 2);
        d.drawText(8, 48, settings_.transport == 1 ? "USB -> BLE" : "BLE -> USB", kWarn, 2);
        d.drawText(8, 84, ui::reboot(lang), kDim, 1);
        d.drawText(8, 112, ui::confirm(lang), kText, 1);
    } else if (view_ == View::ConfirmClear) {
        const bool usb = settings_.transport == 1;
        d.drawText(8, 16, ui::clear(lang), kText, 2);
        d.drawText(8, 56, usb ? ui::bleOnly(lang) : ui::allSlots(lang), kWarn, 1);
        d.drawText(8, 112, usb ? ui::back(lang) : ui::confirm(lang), kText, 1);
    } else if (view_ == View::About) {
        d.drawText(8, 12, ui::items[ItAbout](lang), kText, 2);
        d.drawText(8, 46, "Cardputer-Keyboard-Mouse", kText, 1);
        snprintf(buf, sizeof(buf), "%s %s", ui::version(lang), kFirmwareVersion);
        d.drawText(8, 66, buf, kDim, 1);
        snprintf(buf, sizeof(buf), "%s  %s", ui::storage(lang), host_.backendName());
        d.drawText(8, 83, buf, kDim, 1);
        d.drawText(8, 112, ui::back(lang), kText, 1);
    } else {
        static_assert(sizeof(ui::items) / sizeof(*ui::items) == ItemCount);
        d.fillRect(0, 0, d.width(), 17, kSelBg);
        snprintf(buf, sizeof(buf), "%s  %u/%u", ui::settings(lang), sel_ + 1, ItemCount);
        d.drawText(4, 2, buf, kText, 1);
        d.drawText(144, 2, "; .  Enter  BS", kDim, 1);

        // Seven 16-pixel rows leave room for the CJK font and the header.
        constexpr int visible = 7;
        int first = sel_ < visible / 2 ? 0 : sel_ - visible / 2;
        if (first + visible > ItemCount) first = ItemCount - visible;
        for (int i = first; i < first + visible; ++i) {
            const int y = 20 + (i - first) * 16;
            if (i == sel_) d.fillRect(0, y - 2, d.width(), 16, kSelBg);
            formatValue(i, buf, sizeof(buf));
            d.drawText(5, y, ui::items[i](lang), kText, 1);
            d.drawText(145, y, buf, i == sel_ ? kWarn : kDim, 1);
        }
    }
    d.flush();
}
