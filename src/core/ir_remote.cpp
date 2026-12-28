#include "ir_remote.h"

#include <charconv>
#include <cstring>

namespace ir {
namespace {
using View = std::string_view;

View trim(View s) {
    const auto start = s.find_first_not_of(" \t\r");
    if (start == View::npos) return {};
    return s.substr(start, s.find_last_not_of(" \t\r") - start + 1);
}

View take(View& s, char separator) {
    const auto end = s.find(separator);
    const View part = s.substr(0, end);
    s.remove_prefix(end == View::npos ? s.size() : end + 1);
    return trim(part);
}

bool number(View s, unsigned& value, int base = 10) {
    if (s.empty()) return false;
    const auto end = s.data() + s.size();
    const auto result = std::from_chars(s.data(), end, value, base);
    return result.ec == std::errc{} && result.ptr == end;
}

// Flipper encodes integers as four little-endian hex bytes.
bool readWord(View s, unsigned& out) {
    unsigned word = 0;
    for (int i = 0; i < 4; ++i) {
        unsigned byte;
        const View token = take(s, ' ');
        if (token.size() != 2 || !number(token, byte, 16)) return false;
        word |= byte << (8 * i);
        s = trim(s);
    }
    if (!s.empty()) return false;
    out = word;
    return true;
}

struct Record {
    View name, type, protocol, address, command, frequency, data;
    bool invalid = false;

    void field(View key, View value) {
        View* dest = nullptr;
        if (key == "type") dest = &type;
        else if (key == "protocol") dest = &protocol;
        else if (key == "address") dest = &address;
        else if (key == "command") dest = &command;
        else if (key == "frequency") dest = &frequency;
        else if (key == "data") dest = &data;
        else return; // Carrier duty is fixed by IRremote.
        if (!dest->empty() || value.empty()) invalid = true;
        *dest = value;
    }

    bool decode(Signal& signal) const {
        struct Format { View name; Protocol id; uint16_t maxAddress, maxCommand; };
        static constexpr Format formats[] = {
            {"NEC", Protocol::Nec, 255, 255},
            {"NECext", Protocol::NecExt, 65535, 65535},
            {"Samsung32", Protocol::Samsung, 255, 255},
            {"SIRC", Protocol::Sony12, 31, 127},
            {"SIRC15", Protocol::Sony15, 255, 127},
            {"SIRC20", Protocol::Sony20, 8191, 127},
            {"RC5", Protocol::Rc5, 31, 63},
            {"RC5X", Protocol::Rc5, 31, 63},
            {"RC6", Protocol::Rc6, 255, 255},
            {"RCA", Protocol::Rca, 15, 255},
        };
        unsigned addr, cmd;
        if (!readWord(address, addr) || !readWord(command, cmd)) return false;
        if (protocol == "Kaseikyo" && addr <= 0x3ffffff && cmd <= 0x3ff) {
            // Flipper packs the vendor, genre nibbles and two ID bits separately
            // from the twelve address and eight command bits used by IRremote.
            signal.protocol = Protocol::Kaseikyo;
            signal.vendor = (addr >> 8) & 0xffff;
            signal.address = ((addr & 0xf0) >> 4) | ((addr & 15) << 4) | ((cmd & 15) << 8);
            signal.command = (cmd >> 4) | ((addr >> 18) & 0xc0);
            return true;
        }
        for (const auto& f : formats) {
            if (protocol != f.name) continue;
            if (addr > f.maxAddress || cmd > f.maxCommand) return false;
            signal.protocol = f.id;
            signal.address = addr;
            signal.command = protocol == "RC5X" ? cmd | 0x40 : cmd;
            return true;
        }
        return false;
    }

    bool decodeRaw(Signal& signal, uint32_t* timings, size_t capacity) const {
        unsigned hz;
        if (!number(frequency, hz) || hz < 30000 || hz > 60000) return false;
        unsigned total = 0;
        View rest = data;
        while (!rest.empty()) {
            unsigned us;
            if (signal.length >= capacity || signal.length >= 1024 ||
                !number(take(rest, ' '), us) || us == 0 || us > 500000 - total) return false;
            // Limit continuous LED marks and the time spent in one blocking send.
            if (signal.length % 2 == 0 && us > 20000) return false;
            total += us;
            timings[signal.length++] = us;
            rest = trim(rest);
        }
        signal.protocol = Protocol::Raw;
        signal.khz = static_cast<uint8_t>((hz + 500) / 1000);
        signal.timings = timings;
        return signal.length >= 3;
    }
};
} // namespace

bool Remote::add(View name, Signal signal) {
    if (count_ == kButtons || name.empty() || name.size() >= sizeof(Button::name) ||
        name.find('\0') != View::npos) return false;
    Button& button = buttons_[count_++];
    memcpy(button.name, name.data(), name.size());
    button.name[name.size()] = '\0';
    button.signal = signal;
    return true;
}

void Remote::load(View file) {
    clear();
    const auto type = take(file, '\n');
    if ((type != "Filetype: IR signals file" && type != "Filetype: Bruce IR File") ||
        take(file, '\n') != "Version: 1") return;
    Record record{};
    auto finish = [&]() {
        if (record.invalid || record.name.empty()) return;
        Signal signal{};
        if (record.type == "parsed" && record.decode(signal)) {
            add(record.name, signal);
        } else if (record.type == "raw" &&
                   record.decodeRaw(signal, timings_ + used_, kTimings - used_) &&
                   add(record.name, signal)) {
            used_ += signal.length;
        }
    };
    while (!file.empty() && count_ < kButtons) {
        View line = take(file, '\n');
        if (line.empty() || line.front() == '#') continue;
        const View key = take(line, ':');
        if (key == "name") {
            finish();
            record = {};
            record.name = trim(line);
        } else {
            record.field(key, trim(line));
        }
    }
    finish();
}
} // namespace ir
