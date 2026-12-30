#pragma once

#include "../core/ir_remote.h"

namespace IrCardputer {
    size_t fileCount();
    void list(const char* path, int offset, ir::Page& page, const char* filter);
    void load(const char* path, ir::Remote& remote);
    void send(const ir::Signal& signal);
}
