// Cardputer-Keyboard-Mouse — assembly root and main loop (guide §9).
// Single cooperative task: ALL I2C access (keyboard / IMU / battery) happens
// here; transport callbacks only set flags (shared-bus rule, reference §12.2).
#include <M5Cardputer.h>

#include "core/input_router.h"
#include "core/key_state_tracker.h"
#include "core/mouse_engine.h"
#include "core/settings.h"
#include "drivers/display_m5.h"
#include "drivers/hid_ble.h"
#include "drivers/hid_usb.h"
#include "drivers/usb_mic.h"
#include "drivers/imu_cardputer.h"
#include "drivers/ir_cardputer.h"
#include "drivers/keys_cardputer.h"
#include "drivers/settings_store.h"
#include "ui/menu.h"
#include "ui/screen_orientation.h"
#include "ui/status_bar.h"

namespace {

Settings        settings;
SettingsStore   store;
KeysCardputer   keySource;
ImuCardputer    imuSource;
MouseEngine     mouseEngine;
KeyStateTracker tracker;
InputRouter     router;
DisplayM5       display;
ScreenOrientation orientation;
StatusBar       statusBar;
UsbHidTransport usbTransport;
BleHidTransport bleTransport;
IHidTransport*  transport = nullptr;

bool imuOk = false;
uint8_t usbVoiceOverride = voice::Off;
volatile bool capsLock = false;
int batteryPct = -1;

// Deferred (debounced) settings save: coalesce bursts of menu changes.
bool     savePending = false;
bool     saveRetried = false;
uint32_t saveRequestMs = 0;
constexpr uint32_t kSaveDebounceMs = 500;

void scheduleSave() {
    savePending = true;
    saveRetried = false;
    saveRequestMs = millis();
}

void flushSettings(bool menuClosed) {
    if (!savePending || (!menuClosed && millis() - saveRequestMs < kSaveDebounceMs)) return;
    savePending = false;
    if (store.save(settings)) return;
    log_w("Settings write failed (%s)", store.backendName());
    // A transient card error shouldn't lose a language change. Avoid repeatedly
    // blocking the input loop on a missing or unwritable card.
    if (!saveRetried) {
        savePending = saveRetried = true;
        saveRequestMs = millis();
    }
}

MouseTuning makeTuning(const Settings& s) {
    MouseTuning t;
    t.sensLevel = s.sensLevel;
    return t;
}

void ledCallback(uint8_t leds, void*) {
    capsLock = (leds & 0x02) != 0;  // bit1 = CapsLock (D6)
}

// ---- menu host: apply settings changes -------------------------------------

class HostImpl : public MenuHost {
public:
    void onTransportChange(uint8_t t) override {
        settings.transport = t;
        store.save(settings);  // synchronous: we reboot right away (D1)
        delay(100);
        ESP.restart();
    }
    void onSlotChange(uint8_t slot) override {
        scheduleSave();
        transport->switchHostSlot(slot);
    }
    void onClearBonds() override {
        transport->clearBonding();
        for (auto& profile : settings.bleVoice) profile = voice::Off;
        scheduleSave();
    }
    void onSettingsChanged() override {
        mouseEngine.configure(makeTuning(settings));
        display.setBrightnessPct(settings.brightness);  // idempotent, instant feedback
        scheduleSave();
    }
    void onRecalibrate() override { mouseEngine.requestRecalibration(); }
    size_t irFileCount() const override { return IrCardputer::fileCount(); }
    void listIr(const char* path, int offset, ir::Page& page, const char* filter) override {
        IrCardputer::list(path, offset, page, filter);
    }
    void loadIr(const char* path, ir::Remote& remote) override { IrCardputer::load(path, remote); }
    bool saveFavorite(const char* path) override { return store.saveFavorite(path); }
    bool readFavorite(char* path, size_t size) override { return store.readFavorite(path, size); }
    void sendIr(const ir::Signal& signal) override { IrCardputer::send(signal); }
    const char* backendName() const override { return store.backendName(); }
};

HostImpl menuHost;
Menu     menu(settings, menuHost);

// ---- BtnA: short press is routed as a click, >=700 ms toggles the menu -----

constexpr uint32_t kMenuHoldMs = 700;
bool     btnPrev = false;
bool     btnLongFired = false;
uint32_t btnDownMs = 0;

// Router suspension (D11) is synced to menu.isOpen() every loop iteration in
// loop(): the menu also closes itself (back key, Recalibrate), not only here.
void toggleMenu() {
    if (menu.isOpen()) menu.close(); else menu.open();
}

// ---- screen auto-off (FR: blank after 20 s of inactivity) ------------------
// Activity = key events, BtnA, outgoing HID traffic (typing / tilt / clicks)
// or a connection-state change. Input keeps flowing while the screen is off:
// the panel is only a status display, so waking never swallows a key.

constexpr uint32_t kScreenOffMs = 20000;
uint32_t lastActivityMs = 0;
bool     screenOff = false;
bool     wasConnected = false;

void noteActivity(uint32_t now) {
    lastActivityMs = now;
    if (screenOff) {
        screenOff = false;
        display.wakePanel();
        statusBar.invalidate();  // full repaint on the next uiTick
    }
}

// ---- UI tick (10 Hz) --------------------------------------------------------

bool menuWasOpen = false;

void uiTick() {
    if (display.setFlipped(orientation.flipped(settings.orientation))) {
        menu.invalidate();
        statusBar.invalidate();
    }
    if (menu.isOpen()) {
        menuWasOpen = true;
        menu.draw(display);
        return;
    }
    if (menuWasOpen) {
        menuWasOpen = false;
        statusBar.invalidate();  // repaint over the menu even if the model is unchanged
    }
    StatusBar::Model m;
    m.language = settings.language;
    m.usb = (settings.transport == 1);
    m.slot = transport->hostSlot();
    if (transport->connected()) {
        m.connState = 2;
    } else if (!m.usb && bleTransport.advertising()) {
        m.connState = 1;
    } else {
        m.connState = 0;
    }
    m.mode = static_cast<uint8_t>(router.mode());
    m.caps = capsLock;
    m.micActive = usbMic::active();
    m.voiceAuto = settings.dictation == voice::Auto;
    m.voiceDetected = m.voiceAuto && m.usb && usbVoiceOverride == voice::Off;
    m.voiceProfile = router.dictationProfile();
    m.sens = settings.sensLevel;
    m.battery = batteryPct;
    m.calibrated = mouseEngine.calibrated();
    m.moveEnabled = router.cursorMoveEnabled();
    m.arrowSource = router.arrowSourceActive();
    m.imuFailed = !imuOk;
    statusBar.setModel(m);
    statusBar.draw(display);
}

// Simple periodic scheduler helper (guide §9).
bool elapsed(uint32_t now, uint32_t& last, uint32_t interval) {
    if (now - last >= interval) {
        last = now;
        return true;
    }
    return false;
}

uint32_t tImu = 0, tHid = 0, tUi = 0, tBat = 0, tBleBat = 0;
uint32_t lastImuUs = 0;

} // namespace

void setup() {
    auto cfg = M5.config();
    M5Cardputer.begin(cfg, true);

    display.begin();
    store.begin();
    store.load(settings);  // failure leaves defaults
    display.setBrightnessPct(settings.brightness);

    imuOk = imuSource.begin();
    if (!imuOk) router.forceArrowSource(true);  // D14 fallback
    mouseEngine.configure(makeTuning(settings));
    router.attach(&mouseEngine, &settings);

    // D1: only one HID channel is driven. The USB HID interfaces always exist
    // in the descriptor (global construction), but NimBLE is only brought up
    // in BLE mode and USB HID is only fed in USB mode.
    if (settings.transport == 1) {
        usbTransport.begin(settings);
        transport = &usbTransport;
    } else {
        bleTransport.begin(settings);
        transport = &bleTransport;
    }
    transport->onLed(ledCallback, nullptr);

    batteryPct = M5Cardputer.Power.getBatteryLevel();
    lastActivityMs = millis();
    uiTick();
    log_i("Cardputer-Keyboard-Mouse up, transport=%s, IMU=%d, settings=%s",
          settings.transport == 1 ? "USB" : "BLE", imuOk ? 1 : 0, store.backendName());
}

void loop() {
    const uint32_t now = millis();
    const bool menuOpenAtStart = menu.isOpen();

    M5Cardputer.update();  // keyboard FIFO + BtnA (I2C, main task only)
    if (settings.transport == 1) {
        if (!usbTransport.connected() || settings.dictation != voice::Auto)
            usbVoiceOverride = voice::Off;
        router.setAutoHost(usbVoiceOverride ? usbVoiceOverride : usbTransport.detectedHost());
    } else {
        router.setAutoHost(transport->connected() ? settings.bleVoice[settings.bleSlot] : voice::Off);
    }
    keySource.poll();
    tracker.update(keySource.pressedMask(), [&](KeyStateTracker::Event e) {
        noteActivity(now);
        router.onKeyEvent(e.keyId, e.down);
        if (menu.isOpen() && e.down) menu.handleKey(e.keyId);
    });
    if (router.takeHostCycle() && transport->connected()) {
        if (settings.transport == 1) {
            usbVoiceOverride = voice::nextHost(usbVoiceOverride);
        } else {
            auto& profile = settings.bleVoice[settings.bleSlot];
            profile = voice::nextHost(profile);
            scheduleSave();
        }
    }

    // BtnA: router sees the raw level (short press = click); a >=700 ms hold
    // toggles the settings menu once per press.
    const bool btnDown = M5Cardputer.BtnA.isPressed();
    if (btnDown) noteActivity(now);
    router.onButtonA(btnDown);
    if (btnDown && !btnPrev) {
        btnDownMs = now;
        btnLongFired = false;
    }
    if (btnDown && !btnLongFired && now - btnDownMs >= kMenuHoldMs) {
        btnLongFired = true;
        toggleMenu();
    }
    btnPrev = btnDown;

    // D11: mute HID while the menu is open. Synced here (setSuspended is
    // idempotent) because the menu closes itself on the back key / Recalibrate.
    router.setSuspended(menu.isOpen());

    // IMU sampling at ~200 Hz (>= FR-9 100 Hz), polling only (no INT pin).
    if (imuOk && elapsed(now, tImu, 5)) {
        AccelSample a;
        if (imuSource.readAccel(a)) {
            const uint32_t nowUs = micros();
            uint32_t dtUs = nowUs - lastImuUs;
            lastImuUs = nowUs;
            if (dtUs == 0 || dtUs > 50000) dtUs = 5000;  // first sample / hiccup guard
            mouseEngine.feedAccel(a, dtUs);
            orientation.feed(a, now);
        }
    }

    // HID collect at 250 Hz: USB sends nearly every tick, BLE is throttled by
    // the connection interval. Key reports must not be lost -> retry; mouse
    // deltas may drop (state is corrected by the next frame).
    if (elapsed(now, tHid, 4)) {
        auto out = router.collect(now);
        if (out.kbDirty && !transport->sendKeyboard(out.kb)) router.keepKbDirty();
        if (out.consumerDirty && !transport->sendConsumer(out.consumer)) router.retryConsumer(out.consumer);
        if (out.msDirty) transport->sendMouse(out.ms);
        if (out.kbDirty || out.msDirty) noteActivity(now);  // typing / tilt / clicks
    }

    // Connection changes wake the screen so the new link state is visible.
    const bool connNow = transport->connected();
    if (settings.transport == 1 && settings.usbMic) {
        usbMic::poll(router.micHeld(), connNow);
        if (usbMic::active()) noteActivity(now);
    }
    if (connNow != wasConnected) {
        wasConnected = connNow;
        noteActivity(now);
    }

    if (!screenOff && now - lastActivityMs >= kScreenOffMs) {
        screenOff = true;
        display.sleepPanel();
    }

    if (elapsed(now, tUi, 100)) {
        if (settings.transport == 0) bleTransport.poll();
        if (!screenOff) uiTick();
    }

    if (elapsed(now, tBat, 5000)) {
        batteryPct = M5Cardputer.Power.getBatteryLevel();
    }
    if (settings.transport != 1 && elapsed(now, tBleBat, 60000)) {
        bleTransport.setBatteryLevel(batteryPct < 0 ? 100 : static_cast<uint8_t>(batteryPct));
    }

    // Persist the last input mode (FR-16 + FR-17) and debounced saves.
    if (static_cast<uint8_t>(router.mode()) != settings.inputMode) {
        settings.inputMode = static_cast<uint8_t>(router.mode());
        scheduleSave();
    }
    flushSettings(menuOpenAtStart && !menu.isOpen());

    delay(1);  // yield, keeps the loop ~1 kHz
}
