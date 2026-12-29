#pragma once

#include "ir_remote.h"

namespace ir {

// Read the flash-resident directory directly. Only the selected file's block
// needs a RAM buffer. All byte offsets are relative to the start of the pack.
class Library {
public:
    struct Block {
        std::string_view compressed;
        size_t expanded, offset, length;
    };
    explicit Library(std::string_view bytes) : bytes_(bytes) {}
    size_t fileCount() const;
    void list(std::string_view path, int skip, Page& page, std::string_view filter = {}) const;
    bool find(std::string_view path, Block& block) const;

private:
    struct Entry {
        size_t target, offset, length;
    };
    bool locate(std::string_view path, Entry& entry) const;
    std::string_view bytes_;
};

} // namespace ir
