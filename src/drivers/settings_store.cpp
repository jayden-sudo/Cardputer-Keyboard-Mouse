#include "settings_store.h"

#include <Preferences.h>
#include <SD.h>
#include <SPI.h>

namespace {
// Shared SPI bus (reference §3): SCK=G40, MISO=G39, MOSI=G14, SD CS=G12.
// G5 belongs to the Cap-Bus LoRa CS and must not be touched (guide §14.6).
constexpr int kPinSck = 40, kPinMiso = 39, kPinMosi = 14, kPinSdCs = 12;
constexpr const char* kDirPath  = "/kbmouse";
constexpr const char* kFilePath = "/kbmouse/settings.txt";
constexpr const char* kNvsNs    = "kbm";
constexpr const char* kNvsKey   = "cfg";
constexpr size_t kBufSize = 256;
}

void SettingsStore::begin() {
    SPI.begin(kPinSck, kPinMiso, kPinMosi, kPinSdCs);
    sdOk_ = SD.begin(kPinSdCs, SPI, 25000000);
    if (!sdOk_) {
        log_i("SD not available, settings fall back to NVS");
    }
}

// The bookmark survives without a card. Only allow paths inside the built-in library.
bool SettingsStore::saveFavorite(const char* path) {
    Preferences p;
    if (strncmp(path, "/IR/", 4) != 0 || !p.begin(kNvsNs, false)) return false;
    const size_t n = strlen(path) + 1;
    return p.putBytes("irFavorite", path, n) == n;
}

bool SettingsStore::readFavorite(char* path, size_t size) {
    Preferences p;
    if (!p.begin(kNvsNs, true)) return false;
    const size_t n = p.getBytes("irFavorite", path, size);
    return n > 5 && n <= size && path[n - 1] == '\0' && strncmp(path, "/IR/", 4) == 0;
}

bool SettingsStore::load(Settings& s) {
    char buf[kBufSize] = {0};

    if (sdOk_) {
        File f = SD.open(kFilePath, FILE_READ);
        if (!f) return false;
        const size_t n = f.readBytes(buf, sizeof(buf) - 1);
        f.close();
        buf[n] = '\0';
        return s.fromText(buf);
    }

    Preferences p;
    if (!p.begin(kNvsNs, true)) return false;
    const size_t n = p.getBytes(kNvsKey, buf, sizeof(buf) - 1);
    p.end();
    if (n == 0) return false;
    buf[n] = '\0';
    return s.fromText(buf);
}

bool SettingsStore::save(const Settings& s) {
    char buf[kBufSize];
    const size_t n = s.toText(buf, sizeof(buf));
    if (n == 0) return false;

    if (sdOk_) {
        SD.mkdir(kDirPath);  // no-op if it already exists
        File f = SD.open(kFilePath, FILE_WRITE);
        if (!f) return false;
        const size_t written = f.write(reinterpret_cast<const uint8_t*>(buf), n);
        f.close();
        return written == n;
    }

    Preferences p;
    if (!p.begin(kNvsNs, false)) return false;
    const size_t written = p.putBytes(kNvsKey, buf, n);
    p.end();
    return written == n;
}
