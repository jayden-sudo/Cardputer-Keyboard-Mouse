#pragma once
#include "../hal/i_hid_transport.h"

// TinyUSB composite CDC + HID keyboard + HID mouse (guide §7.1).
//
// The USBHIDKeyboard/USBHIDMouse objects live as file-level globals in
// hid_usb.cpp: TinyUSB interfaces must register during global construction,
// before the USB stack builds its descriptor. The keyboard is constructed
// first so the HID interface uses the keyboard boot protocol (BIOS support).
// CDC auto-start is disabled so begin() can add CDC and optional UAC
// after reading settings. BLE mode keeps the USB-Serial-JTAG console.
class UsbHidTransport : public IHidTransport {
public:
    void begin(const Settings& s) override;
    bool connected() const override;
    uint8_t detectedHost() const;
    bool sendKeyboard(const KeyboardReport& r) override;
    bool sendConsumer(uint16_t usage) override;
    bool sendMouse(const MouseReport& r) override;
    void onLed(void (*cb)(uint8_t leds, void* ctx), void* ctx) override;

private:
    uint8_t lastButtons_ = 0;
};
