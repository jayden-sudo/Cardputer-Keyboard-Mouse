#include <unity.h>

#include <string>

#include "../../src/core/keymap.h"
#include "../../src/ui/menu.h"
#include "../../src/ui/status_bar.h"

void setUp() {}
void tearDown() {}

namespace {
struct Host : MenuHost {
    int saves = 0;
    int clears = 0;
    void onSettingsChanged() override { ++saves; }
    void onClearBonds() override { ++clears; }
    void onTransportChange(uint8_t) override {}
    void onSlotChange(uint8_t) override {}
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
    void drawText(int, int, const char* s, uint16_t, uint8_t) override {
        text += s;
        text += '\n';
    }
    void flush() override {}
    bool contains(const char* s) const { return text.find(s) != std::string::npos; }
};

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
    RUN_TEST(test_language_switch_refreshes_menu_and_status);
    RUN_TEST(test_clear_pairing_requires_ble_and_confirmation);
    return UNITY_END();
}
