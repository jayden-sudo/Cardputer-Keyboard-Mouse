#pragma once
#include "../hal/i_key_source.h"

// M5Cardputer.Keyboard (TCA8418 on Adv) -> 56-bit pressed mask.
// Requires M5Cardputer.update() to run every loop (keyboard FIFO drain).
class KeysCardputer : public IKeySource {
public:
    void     poll() override;
    uint64_t pressedMask() override { return mask_; }

private:
    uint64_t mask_ = 0;
};
