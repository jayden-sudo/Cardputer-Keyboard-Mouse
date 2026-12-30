#include <unity.h>

#include <string>

#include "../../src/core/keymap.h"
#include "../../src/ui/menu.h"
#include "../../src/ui/screen_orientation.h"
#include "../../src/ui/status_bar.h"

void setUp() {}
void tearDown() {}

namespace {
struct Host : MenuHost {
    int saves = 0;
    int clears = 0;
    int slot = -1;
    int switches = 0;
    int sends = 0;
    size_t irFileCount() const override { return 2129; }
    std::string favorite;
    bool saveFavorite(const char* path) override { favorite = path; return true; }
    bool readFavorite(char* path, size_t cap) override {
        if (favorite.empty()) return false;
        snprintf(path, cap, "%s", favorite.c_str());
        return true;
    }
    ir::Signal last{};
    void sendIr(const ir::Signal& signal) override { ++sends; last = signal; }
    void listIr(const char* path, int offset, ir::Page& page, const char* filter) override {
        page = {};
        if (std::string(path) == "/IR" && std::string(filter) == "a") {
            page.count = 1;
            page.total = 1;
            page.entries[0] = {"AC.ir", false};
        } else if (std::string(path) == "/IR" && !*filter) {
            page.total = 7;
            page.more = offset == 0;
            page.count = page.more ? 6 : 1;
            page.entries[0] = page.more ? ir::Page::Entry{"ACs", true} : ir::Page::Entry{"TVs", true};
        } else if (std::string(path) == "/infrared") {
            page.more = offset == 0;
            page.count = page.more ? 6 : 1;
            page.entries[0] = page.more ? ir::Page::Entry{"ACs", true} : ir::Page::Entry{"TVs", true};
        } else if (std::string(path) == "/infrared/TVs") {
            page.count = 2;
            page.entries[0] = {"sample.ir", false};
            page.entries[1] = {"invalid.ir", false};
        }
    }
    void loadIr(const char* path, ir::Remote& remote) override {
        remote.clear();
        if (std::string(path) == "/infrared/TVs/sample.ir")
            remote.add("Custom", {ir::Protocol::Nec, 5, 1});
        if (std::string(path) == "/IR/AC.ir")
            remote.add("Cooling", {ir::Protocol::Nec, 1, 5});
    }
    void onSettingsChanged() override { ++saves; }
    void onClearBonds() override { ++clears; }
    int reboots = 0;
    void onTransportChange(uint8_t) override { ++reboots; }
    void onSlotChange(uint8_t s) override { slot = s; ++switches; }
    void onRecalibrate() override {}
    const char* backendName() const override { return "SD"; }
};

struct Screen : IDisplay {
    std::string text;
    Language language = Language::English;
    int width() const override { return 240; }
    int height() const override { return 135; }
    void setLanguage(Language value) override { language = value; }
    void clear(uint16_t) override { text.clear(); }
    void fillRect(int, int, int, int, uint16_t) override {}
    void drawText(int x, int y, const char* s, uint16_t, uint8_t) override {
        if (x >= width() || y >= height()) return;
        text += s;
        text += '\n';
    }
    void flush() override {}
    bool contains(const char* s) const { return text.find(s) != std::string::npos; }
};

void test_settings_version_stays_visible_and_matches_about() {
    Settings settings;
    settings.language = Language::Simplified;
    Host host;
    Screen screen;
    Menu menu(settings, host);
    menu.open();
    menu.draw(screen);
    const auto pos = screen.text.find("版本 ");
    TEST_ASSERT_TRUE(pos != std::string::npos);
    const auto line = screen.text.substr(pos, screen.text.find('\n', pos) - pos);
    TEST_ASSERT_TRUE(line.find("Curated") != std::string::npos);
    menu.handleKey(keyid::Semicolon); // wrap to About
    menu.draw(screen);
    TEST_ASSERT_TRUE(screen.contains(line.c_str()));
    menu.handleKey(keyid::Enter);
    menu.draw(screen);
    TEST_ASSERT_TRUE(screen.contains("CardPilot"));
    TEST_ASSERT_TRUE(screen.contains(line.c_str()));
}

void test_enter_cycles_visible_ble_slot_once_per_press() {
    Settings settings;
    Host host;
    Screen screen;
    Menu menu(settings, host);
    menu.open();
    menu.handleKey(keyid::Dot);
    menu.handleKey(keyid::Dot);
    menu.draw(screen);
    for (int press = 1; press <= 3; ++press) {
        menu.handleKey(keyid::Enter);
        menu.handleKey(keyid::Fn);  // ignored before the next UI tick
        menu.draw(screen);
        TEST_ASSERT_EQUAL(press, host.switches);
        TEST_ASSERT_EQUAL(press % 3, host.slot);
        TEST_ASSERT_EQUAL(host.slot, settings.bleSlot);
        TEST_ASSERT_TRUE(screen.contains(("BLE host slot\n" + std::to_string(host.slot + 1) + "\n").c_str()));
    }
}

void test_remote_only_transmits_on_explicit_keypress() {
    Settings settings;
    settings.language = Language::Simplified;
    Host host;
    Screen screen;
    Menu menu(settings, host);
    menu.open();
    for (int i = 0; i < 4; ++i) menu.handleKey(keyid::Dot);
    menu.handleKey(keyid::Enter);
    menu.draw(screen);
    TEST_ASSERT_TRUE(screen.contains("浏览内置码库"));
    TEST_ASSERT_TRUE(screen.contains("Curated  2129 .ir"));
    TEST_ASSERT_TRUE(screen.contains("Samsung TV"));
    TEST_ASSERT_TRUE(screen.contains("LG TV"));
    menu.handleKey(keyid::Slash);
    menu.draw(screen);
    TEST_ASSERT_TRUE(screen.contains("RGB LED"));
    menu.handleKey(keyid::Comma);
    menu.handleKey(keyid::Dot);
    menu.handleKey(keyid::Dot);
    menu.handleKey(keyid::Enter);
    menu.draw(screen);
    TEST_ASSERT_TRUE(screen.contains("电源"));
    menu.handleKey(keyid::Dot);
    menu.handleKey(keyid::Fn);
    TEST_ASSERT_EQUAL(0, host.sends);
    menu.handleKey(keyid::Enter);
    TEST_ASSERT_EQUAL(1, host.sends);
    TEST_ASSERT_TRUE(host.last.protocol == ir::Protocol::Samsung);
    TEST_ASSERT_EQUAL(7, host.last.command);
    menu.handleKey(keyid::Slash);
    menu.handleKey(1);
    TEST_ASSERT_EQUAL(2, host.sends);
    TEST_ASSERT_TRUE(host.last.protocol == ir::Protocol::Nec);
    TEST_ASSERT_EQUAL(4, host.last.address);
    TEST_ASSERT_EQUAL(8, host.last.command);
    menu.handleKey(keyid::Backspace);
    TEST_ASSERT_TRUE(menu.isOpen());
    menu.handleKey(keyid::Backspace);
    menu.handleKey(keyid::Backspace);
    TEST_ASSERT_FALSE(menu.isOpen());
    TEST_ASSERT_EQUAL(0, host.saves);
}

void test_remote_browses_sd_and_never_reuses_a_failed_load() {
    Settings settings;
    Host host;
    Screen screen;
    Menu menu(settings, host);
    menu.open();
    for (int i = 0; i < 4; ++i) menu.handleKey(keyid::Dot);
    menu.handleKey(keyid::Enter);
    menu.handleKey(keyid::Tab);
    menu.handleKey(keyid::Slash);
    menu.handleKey(keyid::Enter);
    menu.handleKey(keyid::Enter);
    menu.draw(screen);
    TEST_ASSERT_TRUE(screen.contains("Custom"));
    TEST_ASSERT_EQUAL(0, host.sends);
    menu.handleKey(keyid::Enter);
    TEST_ASSERT_EQUAL(1, host.sends);
    TEST_ASSERT_EQUAL(5, host.last.address);
    menu.handleKey(keyid::Backtick);
    menu.handleKey(keyid::Dot);
    menu.handleKey(keyid::Enter);
    menu.handleKey(keyid::Enter);
    menu.handleKey(1);
    TEST_ASSERT_EQUAL(1, host.sends);
    menu.handleKey(keyid::Backtick);
    menu.handleKey(keyid::Backtick);
    menu.draw(screen);
    TEST_ASSERT_TRUE(screen.contains("TVs"));
    menu.handleKey(keyid::Tab);
    menu.draw(screen);
    TEST_ASSERT_TRUE(screen.contains("Samsung TV"));
}

void test_library_filter_and_favorite_do_not_transmit() {
    Settings settings;
    Host host;
    Screen screen;
    Menu menu(settings, host);
    menu.open();
    for (int i = 0; i < 4; ++i) menu.handleKey(keyid::Dot);
    menu.handleKey(keyid::Enter);
    menu.handleKey(keyid::Enter); // first device row opens the library
    menu.draw(screen);
    TEST_ASSERT_TRUE(screen.contains("1/7"));
    menu.handleKey(keyid::Slash);
    menu.draw(screen);
    TEST_ASSERT_TRUE(screen.contains("7/7"));
    TEST_ASSERT_TRUE(screen.contains("TVs"));
    menu.handleKey(30); // A
    menu.draw(screen);
    TEST_ASSERT_TRUE(screen.contains("1/1"));
    TEST_ASSERT_TRUE(screen.contains("AC.ir"));
    menu.handleKey(keyid::Enter);
    menu.handleKey(33); // F
    TEST_ASSERT_EQUAL_STRING("/IR/AC.ir", host.favorite.c_str());
    menu.handleKey(keyid::Backspace);
    menu.handleKey(keyid::Tab);
    menu.handleKey(33);
    menu.draw(screen);
    TEST_ASSERT_TRUE(screen.contains("Cooling"));
    TEST_ASSERT_EQUAL(0, host.sends);
    menu.handleKey(keyid::Enter);
    TEST_ASSERT_EQUAL(5, host.last.command);
    menu.handleKey(keyid::Backspace);
    menu.draw(screen);
    TEST_ASSERT_TRUE(screen.contains("Samsung TV"));
}

void test_dictation_setting_cycles_without_triggering_shortcut() {
    Settings settings;
    Host host;
    Screen screen;
    Menu menu(settings, host);
    menu.open();
    for (int i = 0; i < 5; ++i) menu.handleKey(keyid::Dot);
    for (auto label : {"Auto", "Windows", "Mac/Custom", "ChromeOS", "Android", "Off"}) {
        menu.handleKey(keyid::Enter);
        menu.draw(screen);
        TEST_ASSERT_TRUE(screen.contains(label));
    }
    TEST_ASSERT_EQUAL(6, host.saves);
    TEST_ASSERT_EQUAL(0, settings.dictation);
}

void test_voice_status_updates_on_selection_and_mic_takes_priority() {
    Screen screen;
    StatusBar status;
    StatusBar::Model model;
    model.usb = model.voiceAuto = model.voiceDetected = true;
    model.connState = 2;
    status.setModel(model);
    status.draw(screen);
    TEST_ASSERT_TRUE(screen.contains("Auto ?"));
    TEST_ASSERT_TRUE(screen.contains("Fn+C"));
    model.voiceProfile = voice::Windows;
    status.setModel(model);
    status.draw(screen);
    TEST_ASSERT_TRUE(screen.contains("Auto Windows"));
    model.voiceDetected = false;
    status.setModel(model);
    status.draw(screen);
    TEST_ASSERT_FALSE(screen.contains("Auto Windows"));
    TEST_ASSERT_TRUE(screen.contains("Windows"));
    model.micActive = true;
    status.setModel(model);
    status.draw(screen);
    TEST_ASSERT_TRUE(screen.contains("MIC  USB"));
    TEST_ASSERT_FALSE(screen.contains("Fn+C"));
}

void test_usb_mic_needs_confirmation_and_is_independent() {
    Settings settings;
    settings.transport = 1;
    Host host;
    Menu menu(settings, host);
    menu.open();
    for (int i = 0; i < 6; ++i) menu.handleKey(keyid::Dot);
    menu.handleKey(keyid::Enter);
    menu.handleKey(keyid::Backspace);
    TEST_ASSERT_EQUAL(0, settings.usbMic);
    menu.handleKey(keyid::Enter);
    menu.handleKey(keyid::Enter);
    TEST_ASSERT_EQUAL(1, settings.usbMic);
    TEST_ASSERT_EQUAL(0, settings.dictation);
    TEST_ASSERT_EQUAL(1, host.reboots);
    TEST_ASSERT_EQUAL(1, settings.transport);
}

void test_landscape_rotation_needs_sustained_tilt() {
    ScreenOrientation screen;
    const AccelSample inverted{0, -1, 0}, upright{0, 1, 0};
    for (uint32_t ms = 0; ms < 400; ms += 20) screen.feed(inverted, ms);
    screen.feed({0, 0, 1}, 400);
    screen.feed(inverted, 420);
    screen.feed(inverted, 1000);  // sampling gap
    TEST_ASSERT_FALSE(screen.flipped(0));
    for (uint32_t ms = 1020; ms <= 1400; ms += 20) screen.feed(inverted, ms);
    TEST_ASSERT_TRUE(screen.flipped(0));
    TEST_ASSERT_FALSE(screen.flipped(1));
    for (uint32_t ms = 1420; ms < 2020; ms += 20) screen.feed({0, 1.5f, 0}, ms);
    for (uint32_t ms = 2020; ms < 2620; ms += 20) screen.feed({1, 0, 0}, ms);
    TEST_ASSERT_TRUE(screen.flipped(0));
    for (uint32_t ms = 2620; ms <= 3020; ms += 20) screen.feed(upright, ms);
    TEST_ASSERT_FALSE(screen.flipped(0));
    TEST_ASSERT_TRUE(screen.flipped(2));
}

void test_orientation_menu_keeps_selection_on_repaint() {
    Settings settings;
    settings.language = Language::Simplified;
    Host host;
    Screen screen;
    Menu menu(settings, host);
    menu.open();
    for (int i = 0; i < 3; ++i) menu.handleKey(keyid::Semicolon);
    for (const char* label : {"正向", "倒置", "自动"}) {
        menu.handleKey(keyid::Enter);
        menu.draw(screen);
        screen.text.clear();
        menu.invalidate();
        menu.draw(screen);
        TEST_ASSERT_TRUE(screen.contains(label));
    }
    TEST_ASSERT_EQUAL(3, host.saves);
}

void test_language_switch_refreshes_menu_and_status() {
    Host host;
    Screen screen;
    Settings settings;
    Menu menu(settings, host);
    StatusBar status;
    StatusBar::Model model;
    model.mode = 0;
    menu.open();
    menu.handleKey(keyid::Dot);
    const char* names[] = {"简体中文", "繁體中文", "Français", "Italiano", "Português", "English"};
    const char* modes[] = {"键盘", "鍵盤", "Clavier", "Tastiera", "Teclado", "Keyboard"};
    for (int i = 0; i < 6; ++i) {
        menu.handleKey(keyid::Enter);
        menu.draw(screen);
        TEST_ASSERT_TRUE(screen.contains(names[i]));
        TEST_ASSERT_TRUE(settings.language == screen.language);
        model.language = settings.language;
        status.setModel(model);
        status.draw(screen);
        TEST_ASSERT_TRUE(screen.contains(modes[i]));
    }
    TEST_ASSERT_EQUAL(6, host.saves);
    menu.handleKey(keyid::Semicolon);
    menu.handleKey(keyid::Semicolon);
    menu.draw(screen);
    TEST_ASSERT_TRUE(screen.contains("About"));
}

void test_clear_pairing_requires_ble_and_confirmation() {
    Host host;
    Settings settings;
    settings.transport = 1;
    Menu menu(settings, host);
    menu.open();
    for (int i = 0; i < 3; ++i) menu.handleKey(keyid::Dot);
    menu.handleKey(keyid::Enter);
    menu.handleKey(keyid::Enter);
    TEST_ASSERT_EQUAL(0, host.clears);
    settings.transport = 0;
    menu.handleKey(keyid::Enter);
    TEST_ASSERT_EQUAL(0, host.clears);
    menu.handleKey(keyid::Enter);
    TEST_ASSERT_EQUAL(1, host.clears);
}
} // namespace

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_settings_version_stays_visible_and_matches_about);
    RUN_TEST(test_enter_cycles_visible_ble_slot_once_per_press);
    RUN_TEST(test_remote_only_transmits_on_explicit_keypress);
    RUN_TEST(test_remote_browses_sd_and_never_reuses_a_failed_load);
    RUN_TEST(test_library_filter_and_favorite_do_not_transmit);
    RUN_TEST(test_usb_mic_needs_confirmation_and_is_independent);
    RUN_TEST(test_dictation_setting_cycles_without_triggering_shortcut);
    RUN_TEST(test_voice_status_updates_on_selection_and_mic_takes_priority);
    RUN_TEST(test_landscape_rotation_needs_sustained_tilt);
    RUN_TEST(test_orientation_menu_keeps_selection_on_repaint);
    RUN_TEST(test_language_switch_refreshes_menu_and_status);
    RUN_TEST(test_clear_pairing_requires_ble_and_confirmation);
    return UNITY_END();
}
