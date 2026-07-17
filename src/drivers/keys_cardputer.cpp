#include "keys_cardputer.h"

#include <M5Cardputer.h>

void KeysCardputer::poll() {
    // keyList() returns physical coordinates only (Point2D_t x=col 0..13,
    // y=row 0..3, row 0 = top) — verified against the library's TCA8418
    // remap and _key_value_map. We deliberately avoid keysState(): the
    // library's own Fn/Shift layer logic would fight our keymap (guide §14.4).
    uint64_t m = 0;
    for (const auto& p : M5Cardputer.Keyboard.keyList()) {
        const int id = p.y * 14 + p.x;
        if (id >= 0 && id < 56) m |= (1ULL << id);
    }
    mask_ = m;
}
