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
    void onSettingsChanged() override { ++saves; }
    void onClearBonds() override { ++clears; }
    void onTransportChange(uint8_t) override {}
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
    RUN_TEST(test_enter_cycles_visible_ble_slot_once_per_press);
    RUN_TEST(test_landscape_rotation_needs_sustained_tilt);
    RUN_TEST(test_orientation_menu_keeps_selection_on_repaint);
    RUN_TEST(test_language_switch_refreshes_menu_and_status);
    RUN_TEST(test_clear_pairing_requires_ble_and_confirmation);
    return UNITY_END();
}
