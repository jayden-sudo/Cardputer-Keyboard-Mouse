#include "ir_library.h"
#include <cstring>

namespace ir {
namespace {
using View = std::string_view;

// The directory contains unaligned, little-endian records (tools/pack_ir.py).
uint16_t word(View s) {
    return uint8_t(s[0]) | (uint16_t(uint8_t(s[1])) << 8);
}

uint32_t address(View s) {
    return word(s) | (uint32_t(word(s.substr(2))) << 16);
}

template <typename Visitor>
void browse(View data, size_t pos, Visitor visit) {
    if (pos > data.size() || data.size() - pos < 2) return;
    auto dir = data.substr(pos);
    const auto count = word(dir);
    dir.remove_prefix(2);
    for (unsigned i = 0; i < count; ++i) {
        if (dir.size() < 9) return;
        const size_t n = uint8_t(dir[8]);
        if (!n || n >= sizeof(Page::Entry::name) || dir.size() < 9 + n) return;
        if (!visit(dir.substr(9, n), address(dir), word(dir.substr(4)), word(dir.substr(6)))) return;
        dir.remove_prefix(9 + n);
    }
}
} // namespace

bool Library::locate(View path, Entry& entry) const {
    if (bytes_.size() < 8 || bytes_.substr(0, 4) != "IR01") return false;
    entry = {address(bytes_.substr(4)), 0, 0};
    while (!path.empty()) {
        if (entry.length || path.front() != '/') return false;
        path.remove_prefix(1);
        const auto part = path.substr(0, path.find('/'));
        bool found = false;
        browse(bytes_, entry.target, [&](View name, size_t target, size_t offset, size_t length) {
            if (name != part) return true;
            entry = {target, offset, length};
            found = true;
            return false;
        });
        if (!found) return false;
        path.remove_prefix(part.size());
    }
    return true;
}

size_t Library::fileCount() const {
    Entry root;
    if (!locate({}, root)) return 0;
    size_t files = 0;
    // pack_ir writes children before their parent, up to eight levels deep.
    auto count = [&](auto& self, size_t dir, int depth) -> void {
        browse(bytes_, dir, [&](View, size_t target, size_t, size_t length) {
            if (length) ++files;
            else if (depth < 8 && target < dir) self(self, target, depth + 1);
            return true;
        });
    };
    count(count, root.target, 0);
    return files;
}

void Library::list(View path, int skip, Page& page, View filter) const {
    page.count = 0;
    page.total = 0;
    page.more = false;
    Entry dir;
    if (!locate(path, dir) || dir.length) return;
    browse(bytes_, dir.target, [&](View name, size_t, size_t, size_t length) {
        if (!filter.empty()) {
            char lower[sizeof(Page::Entry::name)];
            for (size_t i = 0; i < name.size(); ++i) {
                const char c = name[i];
                lower[i] = (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
            }
            if (View(lower, name.size()).find(filter) == View::npos) return true;
        }
        ++page.total;
        if (skip-- > 0) return true;
        if (page.count == Page::kRows) {
            page.more = true;
            return true;
        }
        auto& item = page.entries[page.count++];
        item.folder = length == 0;
        memcpy(item.name, name.data(), name.size());
        item.name[name.size()] = '\0';
        return true;
    });
}

bool Library::find(View path, Block& block) const {
    Entry e;
    if (!locate(path, e) || !e.length || e.target > bytes_.size()) return false;
    const auto chunk = bytes_.substr(e.target);
    if (chunk.size() < 4) return false;
    const size_t packed = word(chunk), expanded = word(chunk.substr(2));
    if (!packed || packed > chunk.size() - 4 || expanded > 32768 ||
        e.offset + e.length > expanded) return false;
    block = {chunk.substr(4, packed), expanded, e.offset, e.length};
    return true;
}
} // namespace ir
