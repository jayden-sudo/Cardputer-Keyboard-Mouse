#pragma once
#include <cstdint>

#include "../core/settings.h"
#include "../core/ir_remote.h"
#include "../hal/i_display.h"

// Actions the menu needs from the assembly root (main.cpp).
struct MenuHost {
    virtual ~MenuHost() = default;
    virtual void onTransportChange(uint8_t transport) = 0;  // save + reboot (D1)
    virtual void onSlotChange(uint8_t slot) = 0;            // re-advertise on the new identity
    virtual void onClearBonds() = 0;
    virtual void onSettingsChanged() = 0;                   // re-apply tuning + schedule save
    virtual void onRecalibrate() = 0;
    virtual size_t irFileCount() const = 0;
    virtual void listIr(const char* path, int offset, ir::Page& page, const char* filter) = 0;
    virtual void loadIr(const char* path, ir::Remote& remote) = 0;
    virtual bool saveFavorite(const char* path) = 0;
    virtual bool readFavorite(char* path, size_t size) = 0;
    virtual void sendIr(const ir::Signal& signal) = 0;
    virtual const char* backendName() const = 0;            // "SD" / "NVS"
};

// Settings menu (FR-15). Opened by BtnA long press; while open the router is
// suspended by main.cpp (D11). Keys: ';' up, '.' down, Enter select/cycle,
// '`' or Backspace back/close.
class Menu {
public:
    Menu(Settings& s, MenuHost& h) : settings_(s), host_(h) {}

    void open();
    void close();
    bool isOpen() const { return open_; }

    void handleKey(uint8_t keyId);  // key-down events only
    void draw(IDisplay& d);         // redraws only when dirty
    void invalidate() { dirty_ = true; }

private:
    enum Item : uint8_t {
        ItTransport = 0, ItLanguage, ItSlot, ItClearBonds, ItRemote, ItDictation, ItUsbMic, ItSens, ItClutch,
        ItCursor, ItRecal, ItBright, ItOrientation, ItName, ItAbout, ItemCount
    };
    enum class View : uint8_t { List, ConfirmTransport, ConfirmMic, ConfirmClear, About, Devices, Remote, IrFiles };

    void activate();
    void handleRemote(uint8_t keyId, bool back);
    void drawRemote(IDisplay& d);
    void showDevices();
    void showPreset();
    void showFiles(int offset, int row);
    void formatValue(uint8_t item, char* buf, unsigned cap) const;

    Settings& settings_;
    MenuHost& host_;

    bool    open_ = false;
    bool    dirty_ = false;
    View    view_ = View::List;
    uint8_t sel_ = 0;

    ir::Remote remote_;
    ir::Page files_;
    char folder_[224] = "/infrared";
    char filter_[17] = {};
    char file_[224] = {};
    bool favorite_ = false;
    const char* irNotice_ = nullptr;
    int positions_[9] = {};
    int depth_ = 0;
    int row_ = 0;
    int device_ = 0;
    size_t preset_ = 0;
    size_t button_ = 0;
    bool fromFile_ = false;
    bool sent_ = false;
};
