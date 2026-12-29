#include <unity.h>
#include <string>
#include <fstream>
#include <iterator>
#include "../../src/core/ir_library.h"

#include "../../src/core/ir_remote.h"

void setUp() {}
void tearDown() {}

namespace {
const std::string header = "Filetype: IR signals file\r\nVersion: 1\r\n#\n";
const std::string raw = "name: Fan\ntype: raw\nfrequency: 38000\nduty_cycle: 0.330000\ndata: ";
ir::Remote remote;

void test_flipper_little_endian_and_kaseikyo_fields() {
    remote.load(header +
        "name: Power\ntype: parsed\nprotocol: NECext\naddress: 01 FF 00 00\ncommand: 12 ED 00 00\n#\n"
        "name: TV\ntype: parsed\nprotocol: Kaseikyo\naddress: 80 02 20 00\ncommand: D0 03 00 00");
    TEST_ASSERT_EQUAL(2, remote.size());
    TEST_ASSERT_EQUAL_STRING("Power", remote[0].name);
    TEST_ASSERT_TRUE(remote[0].signal.protocol == ir::Protocol::NecExt);
    TEST_ASSERT_EQUAL_HEX16(0xff01, remote[0].signal.address);
    TEST_ASSERT_EQUAL_HEX16(0xed12, remote[0].signal.command);
    TEST_ASSERT_EQUAL_HEX16(0x2002, remote[1].signal.vendor);
    TEST_ASSERT_EQUAL(8, remote[1].signal.address);
    TEST_ASSERT_EQUAL(61, remote[1].signal.command);
}

void test_bad_records_do_not_leak_into_neighbors() {
    remote.load(header + raw + "9000 4500 560\n#\n" +
        "name: Bad\ntype: parsed\nprotocol: SIRC\naddress: 20 00 00 00\ncommand: 01 00 00 00\n"
        "name: Missing\ntype: parsed\nprotocol: NEC\naddress: 04 00 00 00\n" +
        raw + "2000 0 100\n" + raw + "900 450 123");
    TEST_ASSERT_EQUAL(2, remote.size());
    TEST_ASSERT_EQUAL(38, remote[0].signal.khz);
    TEST_ASSERT_EQUAL(3, remote[0].signal.length);
    TEST_ASSERT_EQUAL(560, remote[0].signal.timings[2]);
    TEST_ASSERT_EQUAL(123, remote[1].signal.timings[2]);
    remote.load("Version: 2\n" + raw + "900 450 123");
    TEST_ASSERT_EQUAL(0, remote.size());
}

void test_reject_unsafe_or_truncated_raw_frames() {
    std::string longFrame;
    for (int i = 0; i < 1025; ++i) longFrame += "100 ";
    remote.load(header + raw + longFrame + "\n" + raw + "500 499500 500\n" +
                raw + "21000 500 500\n" + raw + "900 450 123x\n");
    TEST_ASSERT_EQUAL(0, remote.size());
}

void test_bruce_raw_preserves_long_gaps() {
    remote.load("Filetype: Bruce IR File\nVersion: 1\n" + raw + "900 101740 747");
    TEST_ASSERT_EQUAL(1, remote.size());
    TEST_ASSERT_EQUAL_UINT32(101740, remote[0].signal.timings[1]);
}

void visitPages(const ir::Library& library, const std::string& path, int& files) {
    ir::Page page;
    int offset = 0;
    do {
        library.list(path, offset, page);
        TEST_ASSERT_TRUE(page.count > 0 && page.count <= ir::Page::kRows);
        for (int i = 0; i < page.count; ++i) {
            const auto& entry = page.entries[i];
            const auto child = path + "/" + entry.name;
            if (entry.folder) {
                visitPages(library, child, files);
            } else {
                ir::Library::Block block;
                TEST_ASSERT_TRUE_MESSAGE(library.find(child, block), child.c_str());
                ++files;
            }
        }
        offset += page.count;
        TEST_ASSERT_EQUAL(offset < page.total, page.more);
    } while (page.more);
    TEST_ASSERT_EQUAL(page.total, offset);
}

void test_offline_library_search_and_bounds() {
    for (const char* edition : {"curated", "standard"}) {
        std::ifstream f(std::string("assets/") + edition + "/remotes.bin", std::ios::binary);
        TEST_ASSERT_TRUE(f.good());
        std::string data(std::istreambuf_iterator<char>{f}, {});
        ir::Library library(data);
        int files = 0;
        visitPages(library, "", files);
        TEST_ASSERT_EQUAL(files, library.fileCount());
        TEST_ASSERT_EQUAL(std::string(edition) == "standard" ? 10648 : 2129, files);
        ir::Page page;
        library.list("/TVs", 0, page, "xiaomi");
        TEST_ASSERT_EQUAL(1, page.count);
        TEST_ASSERT_EQUAL(1, page.total);
        TEST_ASSERT_TRUE(page.entries[0].folder);
        ir::Library::Block block;
        TEST_ASSERT_TRUE(library.find("/TVs/Xiaomi/Xiaomi_TV.ir", block));
        TEST_ASSERT_TRUE(block.length > 0 && block.offset + block.length <= block.expanded);
        TEST_ASSERT_FALSE(library.find("/TVs/Xiaomi", block));
        library.list("", 0, page, "_converted_");
        TEST_ASSERT_EQUAL(std::string(edition) == "standard" ? 1 : 0, page.count);
        ir::Library truncated(std::string_view(data).substr(0, 10));
        TEST_ASSERT_FALSE(truncated.find("/TVs/Xiaomi/Xiaomi_TV.ir", block));
    }
}
} // namespace

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_flipper_little_endian_and_kaseikyo_fields);
    RUN_TEST(test_bad_records_do_not_leak_into_neighbors);
    RUN_TEST(test_reject_unsafe_or_truncated_raw_frames);
    RUN_TEST(test_bruce_raw_preserves_long_gaps);
    RUN_TEST(test_offline_library_search_and_bounds);
    return UNITY_END();
}
