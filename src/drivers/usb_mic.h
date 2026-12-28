#pragma once

namespace usbMic {
void begin();  // register before USB.begin()
void poll(bool held, bool connected);
bool active();
}
