#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace ir {

enum class Protocol : uint8_t {
    Nec, NecExt, Samsung, Sony12, Sony15, Sony20, Kaseikyo, Rc5, Rc6, Rca, Raw
};

struct Signal {
    Protocol protocol;
    uint16_t address;
    uint16_t command;
    uint16_t vendor = 0x2002; // Panasonic
    // Raw timings belong to the selected remote, valid until the next load.
    const uint32_t* timings = nullptr;
    uint16_t length = 0;
    uint8_t khz = 0;
};

struct Button {
    char name[32];
    Signal signal;
};

struct Page {
    static constexpr int kRows = 6;
    struct Entry { char name[96]; bool folder; };
    Entry entries[kRows];
    int count = 0;
    int total = 0; // all matching entries, or zero for a streaming SD listing
    bool more = false;
};

// One active remote. Keep storage bounded even for large or malformed SD files.
class Remote {
public:
    void clear() { count_ = 0; used_ = 0; }
    bool add(std::string_view name, Signal signal);
    void load(std::string_view file);
    size_t size() const { return count_; }
    const Button& operator[](size_t index) const { return buttons_[index]; }

private:
    static constexpr size_t kButtons = 64;
    static constexpr size_t kTimings = 4096;
    Button buttons_[kButtons];
    uint32_t timings_[kTimings];
    size_t count_ = 0;
    size_t used_ = 0;
};

} // namespace ir
