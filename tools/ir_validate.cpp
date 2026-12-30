// Host-side filter for pack_ir.py. Use exactly the same parser as the device.
#include "../src/core/ir_remote.h"
#include <fstream>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    if (argc != 2) return 1;
    std::ifstream input(argv[1], std::ios::binary);
    if (!input) return 1;
    ir::Remote remote;
    std::string length;
    while (std::getline(input, length)) {
        const auto n = std::stoul(length);
        if (n > 16000) return 1;
        std::string buf(n, '\0');
        if (!input.read(buf.data(), n)) return 1;
        remote.load(buf);
        std::cout << remote.size() << '\n';
    }
    return input.eof() ? 0 : 1;
}
