#include "ir_cardputer.h"
#include "../core/ir_library.h"

#include <SD.h>
#include <miniz.h>
#include <memory>

// Cardputer Adv IR TX. Use ESP32 hardware PWM without touching the status LED.
#define IR_SEND_PIN 44
#define DISABLE_CODE_FOR_RECEIVER
#define NO_LED_FEEDBACK_CODE
#include <IRremote.hpp>

namespace {
constexpr size_t kMaxBytes = 24 * 1024;

#ifdef IR_STANDARD
#define IR_PACK "_binary_assets_standard_remotes_bin"
#else
#define IR_PACK "_binary_assets_curated_remotes_bin"
#endif
extern const char irStart[] asm(IR_PACK "_start");
extern const char irEnd[] asm(IR_PACK "_end");
const ir::Library library({irStart, static_cast<size_t>(irEnd - irStart)});

void loadEmbedded(const char* path, ir::Remote& remote) {
    ir::Library::Block block;
    if (!library.find(path, block)) return;
    // Keep both the inflater state and output off the Arduino loop stack.
    std::unique_ptr<tinfl_decompressor> inflater(new (std::nothrow) tinfl_decompressor);
    std::unique_ptr<uint8_t[]> out(new (std::nothrow) uint8_t[block.expanded]);
    if (!inflater || !out) return;
    tinfl_init(inflater.get());
    size_t inSize = block.compressed.size(), outSize = block.expanded;
    const auto status = tinfl_decompress(inflater.get(),
        reinterpret_cast<const uint8_t*>(block.compressed.data()), &inSize,
        out.get(), out.get(), &outSize,
        TINFL_FLAG_PARSE_ZLIB_HEADER | TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
    if (status == TINFL_STATUS_DONE && outSize == block.expanded) {
        remote.load({reinterpret_cast<const char*>(out.get() + block.offset), block.length});
    }
}
}

size_t IrCardputer::fileCount() {
    static const size_t count = library.fileCount();
    return count;
}

void IrCardputer::list(const char* path, int offset, ir::Page& page, const char* filter) {
    if (strncmp(path, "/IR", 3) == 0) return library.list(path + 3, offset, page, filter);
    page.count = 0;
    page.total = 0;
    page.more = false;
    if (!SD.exists(path)) return;
    File dir = SD.open(path);
    if (!dir || !dir.isDirectory()) return;
    while (true) {
        bool folder = false;
        String full = dir.getNextFileName(&folder);
        if (!full.length()) break;
        const char* name = strrchr(full.c_str(), '/');
        name = name ? name + 1 : full.c_str();
        if (!*name || *name == '.' || strlen(name) >= sizeof(ir::Page::Entry::name)) continue;
        const char* ext = strrchr(name, '.');
        if (!folder && (!ext || strcasecmp(ext, ".ir") != 0)) continue;
        if (offset > 0) {
            --offset;
            continue;
        }
        if (page.count == ir::Page::kRows) {
            page.more = true;
            break;
        }
        auto& entry = page.entries[page.count++];
        strcpy(entry.name, name);
        entry.folder = folder;
    }
}

void IrCardputer::load(const char* path, ir::Remote& remote) {
    remote.clear();
    if (strncmp(path, "/IR/", 4) == 0) return loadEmbedded(path + 3, remote);
    File file = SD.open(path);
    if (!file || !file.size() || file.size() > kMaxBytes) return;
    const size_t size = file.size();
    std::unique_ptr<char[]> data(new (std::nothrow) char[size]);
    if (data && file.readBytes(data.get(), size) == size) {
        remote.load({data.get(), size});
    }
}

void IrCardputer::send(const ir::Signal& s) {
    using ir::Protocol;
    IrSender.begin();
    switch (s.protocol) {
        case Protocol::Nec: IrSender.sendNEC(s.address, s.command, 0); break;
        case Protocol::NecExt:
            // Both words are literal, even when either high byte is zero.
            IrSender.sendNECRaw(s.address | (uint32_t(s.command) << 16), 0);
            break;
        case Protocol::Samsung: IrSender.sendSamsung(s.address, s.command, 0); break;
        case Protocol::Sony12: IrSender.sendSony(s.address, s.command, 2, 12); break;
        case Protocol::Sony15: IrSender.sendSony(s.address, s.command, 2, 15); break;
        case Protocol::Sony20: IrSender.sendSony(s.address, s.command, 2, 20); break;
        case Protocol::Kaseikyo: IrSender.sendKaseikyo(s.address, s.command, 0, s.vendor); break;
        case Protocol::Rc5: IrSender.sendRC5(s.address, s.command, 0); break;
        case Protocol::Rc6: IrSender.sendRC6(s.address, s.command, 0); break;
        case Protocol::Rca: {
            // Flipper RCA uses a 12-bit payload followed by its complement.
            const uint32_t payload = s.address | (uint32_t(s.command) << 4);
            IrSender.sendPulseDistanceWidth(56, 4000, 4000, 500, 2000, 500, 1000,
                payload | ((payload ^ 0xfff) << 12), 24, PROTOCOL_IS_LSB_FIRST, 0, 0);
            break;
        }
        case Protocol::Raw:
            // IRremote's sendRaw takes uint16_t timings. Captures with repeated
            // frames (e.g. Dyson) can have gaps longer than 65 ms.
            IrSender.enableIROut(s.khz);
            for (uint16_t i = 0; i < s.length; ++i) {
                if (i & 1) IrSender.customDelayMicroseconds(s.timings[i]);
                else IrSender.mark(static_cast<uint16_t>(s.timings[i]));
            }
            break;
    }
}
