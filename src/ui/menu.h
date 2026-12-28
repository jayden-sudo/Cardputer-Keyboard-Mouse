#pragma once
#include <cstdint>

#include "../core/settings.h"
#include "../hal/i_display.h"

// Actions the menu needs from the assembly root (main.cpp).
struct MenuHost {
    virtual ~MenuHost() = default;
    virtual void onTransportChange(uint8_t transport) = 0;  // save + reboot (D1)
    virtual void onSlotChange(uint8_t slot) = 0;            // re-advertise on the new identity
    virtual void onClearBonds() = 0;
    virtual void onSettingsChanged() = 0;                   // re-apply tuning + schedule save
    virtual void onRecalibrate() = 0;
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
        ItTransport = 0, ItLanguage, ItSlot, ItClearBonds, ItSens, ItClutch,
        ItCursor, ItRecal, ItBright, ItOrientation, ItName, ItAbout, ItemCount
    };
    enum class View : uint8_t { List, ConfirmTransport, ConfirmClear, About };

    void activate();
    void formatValue(uint8_t item, char* buf, unsigned cap) const;

    Settings& settings_;
    MenuHost& host_;

    bool    open_ = false;
    bool    dirty_ = false;
    View    view_ = View::List;
    uint8_t sel_ = 0;
};
