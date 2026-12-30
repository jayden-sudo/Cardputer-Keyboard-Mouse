#include "usb_mic.h"
#include <M5Cardputer.h>
#include <USBAudioCard.h>
#include <atomic>

namespace usbMic {
namespace {
constexpr uint32_t kRate = 16000;
constexpr size_t kSamples = kRate / 200; // 5 ms per buffer
int16_t samples[2][kSamples];
USBAudioCard* audio = nullptr;
std::atomic<bool> requested{false}, running{false};
bool started = false;
bool failed = false;

void onInterface(void*, esp_event_base_t, int32_t, void* data) {
    auto& event = static_cast<arduino_usb_audio_card_event_data_t*>(data)->interface_enable;
    if (event.interface == UAC_INTERFACE_MIC) requested = event.enable;
}

// M5Unified releases the filled slot before calling us on the capture task.
// Keep I2C setup/teardown in the main loop and never wait for USB space here.
void onSamples(void*, void* data, size_t count) {
    if (!running) return;
    if (!requested) {
        running = false;
        return;
    }
    audio->write(data, count * sizeof(int16_t));
    if (running && !M5Cardputer.Mic.record(static_cast<int16_t*>(data), count, kRate))
        running = false;
}
}

void begin() {
    static USBAudioCard device(kRate, UAC_BPS_16, UAC_SPK_NONE, UAC_MIC_MONO);
    device.onEvent(ARDUINO_USB_AUDIO_CARD_INTERFACE_ENABLE_EVENT, onInterface);
    if (device.begin()) audio = &device;
}

bool active() { return running; }

void poll(bool held, bool connected) {
    if (!audio) return;
    // A cable change must never transfer a held key to a new host.
    static bool waitForRelease = false;
    if (!connected) {
        requested = false;
        waitForRelease = held;
    }
    if (!held) waitForRelease = false;
    const bool want = connected && requested && held && !waitForRelease;
    auto& mic = M5Cardputer.Mic;
    if (!want) failed = false;
    if (started && (!want || !running)) {
        running = false;
        mic.end(); // waits for release callbacks before the buffers are reused
        started = false;
        failed = want;
    }
    if (!want || failed) {
        // Some hosts keep the interface open across utterances. Maintain
        // the PCM clock with silence, without powering the capture port.
        static const int16_t silence[kSamples] = {};
        static uint32_t last = 0;
        const uint32_t now = micros();
        if (connected && requested && now - last >= 5000) {
            last = now - last > 10000 ? now : last + 5000;
            audio->write(silence, sizeof(silence));
        }
        return;
    }
    if (started) return;
    M5Cardputer.Speaker.end();
    mic.setSampleRate(kRate);
    mic.setBufferReleaseCallback(nullptr, onSamples);
    if (!mic.begin()) {
        failed = true;
        return;
    }
    started = true;
    running = true;
    for (auto& buffer : samples) {
        if (!mic.record(buffer, kSamples, kRate)) {
            running = false;
            break;
        }
    }
}
} // namespace usbMic
