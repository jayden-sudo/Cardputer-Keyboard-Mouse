#include "menu.h"
#include "translations.h"
#include "ir_presets.h"

#include <cstdio>
#include <cstring>

#include "../core/keymap.h"

namespace {
constexpr uint16_t kBg     = 0x0000;
constexpr uint16_t kText   = 0xFFFF;
constexpr uint16_t kDim    = 0x8410;
constexpr uint16_t kSelBg  = 0x0339;  // selection blue
constexpr uint16_t kWarn   = 0xFD20;
constexpr int kSources = 2; // embedded library and TF card
constexpr int kDeviceRows = kSources + std::size(ui::preset::devices);
#ifdef IR_STANDARD
constexpr const char* kEdition = "Standard";
#else
constexpr const char* kEdition = "Curated";
#endif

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

// Keep the suffix visible so that split remotes and similar model names can
// be distinguished. File names may contain multi-byte UTF-8 characters.
const char* fileLabel(const char* name, size_t limit, char* buf) {
    const size_t len = strlen(name);
    if (len <= limit) return name;
    size_t prefix = limit / 2;
    size_t suffix = len - (limit - prefix - 3);
    while (prefix && (name[prefix] & 0xc0) == 0x80) --prefix;
    while ((name[suffix] & 0xc0) == 0x80) ++suffix;
    snprintf(buf, limit + 1, "%.*s...%s", static_cast<int>(prefix), name, name + suffix);
    return buf;
}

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
        case View::Devices:
        case View::Remote:
        case View::IrFiles:
            handleRemote(keyId, back);
            return;
        case View::ConfirmMic:
            if (keyId == keyid::Enter) {
                settings_.usbMic ^= 1;
                if (settings_.transport == 1) host_.onTransportChange(1);
                else host_.onSettingsChanged();
                view_ = View::List;
            } else if (back) {
                view_ = View::List;
            }
            return;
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
        case ItRemote:
            showDevices();
            break;
        case ItDictation:
            if (settings_.dictation == voice::Off) settings_.dictation = voice::Auto;
            else if (settings_.dictation == voice::Auto) settings_.dictation = voice::Windows;
            else settings_.dictation = (settings_.dictation + 1) % voice::Auto;
            host_.onSettingsChanged();
            break;
        case ItUsbMic:
            view_ = View::ConfirmMic;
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

void Menu::showDevices() {
    view_ = View::Devices;
    favorite_ = fromFile_ = sent_ = false;
    irNotice_ = nullptr;
    button_ = 0;
}

void Menu::showPreset() {
    showDevices();
    view_ = View::Remote;
    device_ = kSources + preset_;
    ui::preset::devices[preset_].load(remote_, settings_.language);
}

void Menu::showFiles(int offset, int row) {
    view_ = View::IrFiles;
    fromFile_ = false;
    button_ = 0;
    favorite_ = false;
    host_.listIr(folder_, offset, files_, filter_);
    row_ = row < files_.count ? row : 0;
    positions_[depth_] = offset + row_;
}

void Menu::handleRemote(uint8_t key, bool back) {
    const bool left = key == keyid::Comma, right = key == keyid::Slash;
    const bool up = key == keyid::Semicolon, down = key == keyid::Dot;
    constexpr int rows = ir::Page::kRows;
    int& pos = positions_[depth_];
    sent_ = false;
    irNotice_ = nullptr;
    const bool embedded = strncmp(folder_, "/IR", 3) == 0;
    const KeyAction action = lookup(key, false);
    const uint8_t usage = action.cls == KeyClass::HidKey ? action.code : 0;
    if (view_ == View::IrFiles) {
        const size_t typed = strlen(filter_);
        if (embedded && usage >= 0x04 && usage <= 0x27 && typed < sizeof(filter_) - 1) {
            filter_[typed] = "abcdefghijklmnopqrstuvwxyz1234567890"[usage - 4];
            filter_[typed + 1] = '\0';
            showFiles(0, 0);
        } else if (key == keyid::Backspace && typed) {
            filter_[typed - 1] = '\0';
            showFiles(0, 0);
        } else if (key == keyid::Tab || (back && depth_ == 0)) {
            showDevices();
        } else if (back) {
            filter_[0] = '\0';
            *strrchr(folder_, '/') = '\0';
            const int saved = positions_[--depth_];
            showFiles(saved - saved % rows, saved % rows);
        } else if ((left || (up && !row_)) && pos >= rows) {
            showFiles(pos - row_ - rows, left ? 0 : rows - 1);
        } else if ((right || (down && row_ + 1 == files_.count)) && files_.more) {
            showFiles(pos - row_ + rows, 0);
        } else if (up && row_ > 0) {
            --row_;
            --pos;
        } else if (down && row_ + 1 < files_.count) {
            ++row_;
            ++pos;
        } else if (key == keyid::Enter && files_.count) {
            const auto& entry = files_.entries[row_];
            char path[sizeof(folder_)];
            const int n = snprintf(path, sizeof(path), "%s/%s", folder_, entry.name);
            if (n < 0 || static_cast<size_t>(n) >= sizeof(path)) return;
            if (entry.folder) {
                if (depth_ + 1 >= static_cast<int>(std::size(positions_))) return;
                strcpy(folder_, path);
                if (typed) pos = 0; // the parent's filter is cleared on descent
                filter_[0] = '\0';
                ++depth_;
                showFiles(0, 0);
            } else {
                strcpy(file_, path);
                host_.loadIr(path, remote_);
                fromFile_ = true;
                view_ = View::Remote;
            }
        }
        return;
    }

    const bool devices = view_ == View::Devices;
    if (usage == 0x05 || key == keyid::Tab ||
        (devices && key == keyid::Enter && device_ < kSources)) {
        const bool wantLibrary = usage == 0x05 || (key == keyid::Enter && device_ == 0);
        device_ = wantLibrary ? 0 : 1;
        if (wantLibrary != embedded || (devices && key == keyid::Enter)) {
            strcpy(folder_, wantLibrary ? "/IR" : "/infrared");
            filter_[0] = '\0';
            depth_ = 0;
            showFiles(0, 0);
        } else {
            showFiles(pos - pos % rows, pos % rows);
        }
    } else if (usage == 0x09) { // F = save this built-in file or recall it from presets
        if (fromFile_ && !favorite_) {
            if (embedded && remote_.size()) {
                irNotice_ = host_.saveFavorite(file_) ? ui::irSaved(settings_.language)
                                                     : ui::irSaveError(settings_.language);
            }
        } else if (!fromFile_) {
            if (host_.readFavorite(file_, sizeof(file_))) {
                host_.loadIr(file_, remote_);
                button_ = 0;
                fromFile_ = favorite_ = true;
                view_ = View::Remote;
            } else {
                irNotice_ = ui::irNoFavorite(settings_.language);
            }
        }
    } else if (devices) {
        if (back) view_ = View::List;
        else if (up || down) device_ = (device_ + (up ? kDeviceRows - 1 : 1)) % kDeviceRows;
        else if (left && device_ >= rows) device_ = (device_ / rows - 1) * rows;
        else if (right && (device_ / rows + 1) * rows < kDeviceRows) device_ = (device_ / rows + 1) * rows;
        else if (key == keyid::Enter) {
            preset_ = device_ - kSources;
            showPreset();
        }
    } else if (back) {
        if (fromFile_ && !favorite_) showFiles(pos - pos % rows, pos % rows);
        else showDevices();
    } else if (left || right) {
        constexpr size_t count = std::size(ui::preset::devices);
        if (!fromFile_) preset_ = (preset_ + (left ? count - 1 : 1)) % count;
        showPreset();
    } else if (remote_.size()) {
        const size_t count = remote_.size();
        if (up || down) {
            button_ = (button_ + (up ? count - 1 : 1)) % count;
        } else if (key == keyid::Enter || (key >= 1 && key <= 9 && key <= count)) {
            if (key != keyid::Enter) button_ = key - 1; // physical 1..9
            host_.sendIr(remote_[button_].signal);
            sent_ = true;
        }
    }
}

void Menu::drawRemote(IDisplay& d) {
    const auto lang = settings_.language;
    const bool devices = view_ == View::Devices;
    const bool browsing = view_ == View::IrFiles;
    char buf[64];
    d.fillRect(0, 0, d.width(), 17, kSelBg);
    const char* title = browsing ? strrchr(folder_, '/') + 1 :
        (fromFile_ ? strrchr(file_, '/') + 1 : ui::preset::devices[preset_].name);
    char label[36];
    const bool library = browsing && strncmp(folder_, "/IR", 3) == 0;
    if (devices)
        snprintf(buf, sizeof(buf), "%s   %s  %zu .ir", ui::irDevices(lang), kEdition, host_.irFileCount());
    else if (browsing)
        snprintf(buf, sizeof(buf), "%s  %s", fileLabel(title, 12, label),
                 library ? (*filter_ ? filter_ : ui::irSearch(lang)) : "SD");
    else
        snprintf(buf, sizeof(buf), "%s%s", favorite_ ? "* " : "", fileLabel(title, favorite_ ? 17 : 19, label));
    d.drawText(4, 2, buf, kText, 1);
    if (browsing && files_.total) {
        snprintf(buf, sizeof(buf), "%d/%d", positions_[depth_] + 1, files_.total);
        d.drawText(184, 2, buf, kWarn, 1);
    } else if (!browsing && !devices) {
        snprintf(buf, sizeof(buf), "B %s  Tab SD", ui::irLibrary(lang));
        d.drawText(126, 2, buf, kWarn, 1);
    }
    const int count = devices ? kDeviceRows : browsing ? files_.count : static_cast<int>(remote_.size());
    const int selected = devices ? device_ : browsing ? row_ : static_cast<int>(button_);
    const int first = selected / ir::Page::kRows * ir::Page::kRows;
    if (!count) {
        d.drawText(5, 48, browsing ? ui::irEmpty(lang) : ui::irInvalid(lang), kWarn, 1);
        if (browsing && !library) d.drawText(5, 72, "/infrared/*.ir", kText, 1);
    }
    for (int i = first; i < count && i < first + ir::Page::kRows; ++i) {
        const int y = 20 + (i - first) * 16;
        if (i == selected) d.fillRect(0, y - 2, d.width(), 16, kSelBg);
        if (devices) {
            if (i == 0) snprintf(buf, sizeof(buf), "> %s  B", ui::irBrowse(lang));
            else if (i == 1) snprintf(buf, sizeof(buf), "> SD /infrared  Tab");
            else snprintf(buf, sizeof(buf), "  %s", ui::preset::devices[i - kSources].name);
        } else if (browsing) {
            const auto& entry = files_.entries[i];
            snprintf(buf, sizeof(buf), "%c %s", entry.folder ? '>' : ' ', fileLabel(entry.name, 35, label));
        } else {
            snprintf(buf, sizeof(buf), "%2d  %s", i + 1, fileLabel(remote_[i].name, 25, label));
        }
        d.drawText(5, y, buf, kText, 1);
        if (i == selected && sent_) d.drawText(183, y, ui::irSent(lang), kWarn, 1);
        if ((browsing && i == ir::Page::kRows - 1 && files_.more) ||
            (devices && i == first + ir::Page::kRows - 1 && i + 1 < count))
            d.drawText(230, y, ">", kWarn, 1);
    }
    d.drawText(3, 119, irNotice_ ? irNotice_ : devices ? ui::irChoose(lang) :
               browsing ? ui::irFiles(lang) : ui::irKeys(lang),
               irNotice_ ? kWarn : kDim, 1);
}

void Menu::formatValue(uint8_t item, char* buf, unsigned cap) const {
    switch (item) {
        case ItTransport: snprintf(buf, cap, "%s", settings_.transport == 1 ? "USB" : "BLE"); break;
        case ItLanguage:  snprintf(buf, cap, "%s", ui::languageName(settings_.language)); break;
        case ItDictation: {
            snprintf(buf, cap, "%s", ui::voiceName(settings_.dictation, settings_.language));
            break;
        }
        case ItUsbMic:    snprintf(buf, cap, "%s", settings_.usbMic ? "Fn+V" : ui::disabled(settings_.language)); break;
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

    auto drawVersion = [&](int y) {
        snprintf(buf, sizeof(buf), "%s %s  %s", ui::version(lang), kFirmwareVersion, kEdition);
        d.drawText(8, y, buf, kDim, 1);
    };

    if (view_ == View::Devices || view_ == View::Remote || view_ == View::IrFiles) {
        drawRemote(d);
    } else if (view_ == View::ConfirmMic) {
        d.drawText(8, 12, ui::items[ItUsbMic](lang), kText, 1);
        d.drawText(8, 48, settings_.usbMic ? ui::disabled(lang) : ui::holdMic(lang), kWarn, 1);
        if (settings_.transport == 1) d.drawText(8, 84, ui::reboot(lang), kDim, 1);
        d.drawText(8, 112, ui::confirm(lang), kText, 1);
    } else if (view_ == View::ConfirmTransport) {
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
        drawVersion(66);
        snprintf(buf, sizeof(buf), "%s  %s", ui::storage(lang), host_.backendName());
        d.drawText(8, 83, buf, kDim, 1);
        d.drawText(8, 112, ui::back(lang), kText, 1);
    } else {
        static_assert(sizeof(ui::items) / sizeof(*ui::items) == ItemCount);
        d.fillRect(0, 0, d.width(), 17, kSelBg);
        snprintf(buf, sizeof(buf), "%s  %u/%u", ui::settings(lang), sel_ + 1, ItemCount);
        d.drawText(4, 2, buf, kText, 1);
        d.drawText(144, 2, "; .  Enter  BS", kDim, 1);

        // Reserve the last line for the version, including while scrolling.
        constexpr int visible = 6;
        int first = sel_ < visible / 2 ? 0 : sel_ - visible / 2;
        if (first + visible > ItemCount) first = ItemCount - visible;
        for (int i = first; i < first + visible; ++i) {
            const int y = 20 + (i - first) * 16;
            if (i == sel_) d.fillRect(0, y - 2, d.width(), 16, kSelBg);
            formatValue(i, buf, sizeof(buf));
            d.drawText(5, y, ui::items[i](lang), kText, 1);
            d.drawText(145, y, buf, i == sel_ ? kWarn : kDim, 1);
        }
        drawVersion(118);
    }
    d.flush();
}
