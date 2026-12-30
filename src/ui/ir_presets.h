#pragma once
#include <iterator>

#include "../core/ir_remote.h"
#include "translations.h"

namespace ui {
// Flipper-IRDB (CC0), see docs/infrared.md for the individual source files.
namespace preset {
constexpr Text power{"Power", "电源", "電源", "Marche/arrêt", "Accensione", "Ligar/desligar"};
constexpr Text louder{"Volume +", "音量 +", "音量 +", "Volume +", "Volume +", "Volume +"};
constexpr Text quieter{"Volume -", "音量 -", "音量 -", "Volume -", "Volume -", "Volume -"};
constexpr Text mute{"Mute", "静音", "靜音", "Muet", "Muto", "Mudo"};
constexpr Text next{"Channel +", "频道 +", "頻道 +", "Chaîne +", "Canale +", "Canal +"};
constexpr Text prev{"Channel -", "频道 -", "頻道 -", "Chaîne -", "Canale -", "Canal -"};
constexpr Text input{"Source", "信号源", "訊號源", "Source", "Sorgente", "Fonte"};
constexpr Text speed{"Fan speed", "风速", "風速", "Ventilation", "Ventola", "Ventilação"};
constexpr Text swing{"Swing", "摆风", "擺風", "Oscillation", "Oscillazione", "Oscilação"};
constexpr Text timer{"Timer", "定时", "定時", "Minuterie", "Timer", "Temporizador"};
constexpr Text mode{"Mode", "模式", "模式", "Mode", "Modalità", "Modo"};
constexpr Text warmer{"Temp +", "温度 +", "溫度 +", "Temp +", "Temp +", "Temp +"};
constexpr Text cooler{"Temp -", "温度 -", "溫度 -", "Temp -", "Temp -", "Temp -"};
constexpr Text freeze{"Freeze", "画面冻结", "畫面凍結", "Arrêt image", "Fermo immagine", "Congelar"};
constexpr Text on{"On", "开灯", "開燈", "Allumer", "Accendi", "Ligar"};
constexpr Text off{"Off", "关灯", "關燈", "Éteindre", "Spegni", "Desligar"};
constexpr Text brighter{"Brightness +", "亮度 +", "亮度 +", "Luminosité +", "Luminosità +", "Brilho +"};
constexpr Text dimmer{"Brightness -", "亮度 -", "亮度 -", "Luminosité -", "Luminosità -", "Brilho -"};
constexpr Text red{"Red", "红色", "紅色", "Rouge", "Rosso", "Vermelho"};
constexpr Text green{"Green", "绿色", "綠色", "Vert", "Verde", "Verde"};
constexpr Text blue{"Blue", "蓝色", "藍色", "Bleu", "Blu", "Azul"};
constexpr Text white{"White", "白色", "白色", "Blanc", "Bianco", "Branco"};

struct Key { const Text& label; uint8_t code; uint16_t address = 0; };
struct Device {
    const char* name;
    ir::Protocol protocol;
    uint16_t address;
    const Key* keys;
    size_t count;

    void load(ir::Remote& remote, Language lang) const {
        remote.clear();
        for (size_t i = 0; i < count; ++i) {
            const Key& key = keys[i];
            remote.add(key.label(lang), {protocol, key.address ? key.address : address, key.code});
        }
    }
};

constexpr Key samsung[] = {{power,2}, {louder,7}, {quieter,11}, {mute,15}, {next,18}, {prev,16}, {input,1}};
constexpr Key lg[] = {{power,8}, {louder,2}, {quieter,3}, {mute,9}, {next,0}, {prev,1}, {input,11}};
constexpr Key sony[] = {{power,21}, {louder,18}, {quieter,19}, {mute,20}, {next,16}, {prev,17}, {input,37}};
constexpr Key panasonic[] = {{power,61}, {louder,32}, {quieter,33}, {mute,50}, {next,52}, {prev,53}};
constexpr Key tcl[] = {{power,0x54}, {louder,0xf4}, {quieter,0x74}, {mute,0xfc}};
constexpr Key midea[] = {{power,0x12}, {warmer,0x1a}, {cooler,0x13}, {mode,2}, {speed,14}, {swing,15}, {timer,27}};
constexpr Key honeywell[] = {{power,29}, {speed,26}, {swing,24}, {timer,13}};
constexpr Key epson[] = {{power,0x90}, {louder,0x98}, {quieter,0x99}, {input,0x8c}, {freeze,0x92}};
constexpr Key yamaha[] = {{power,0x2a,0x7e}, {louder,0x1a}, {quieter,0x1b}, {mute,0x1c}};
constexpr Key rgb[] = {{on,3}, {off,2}, {brighter,0}, {dimmer,1}, {red,4}, {green,5}, {blue,6}, {white,7}};

using ir::Protocol;
constexpr Device devices[] = {
    {"Samsung TV", Protocol::Samsung, 7, samsung, std::size(samsung)},
    {"LG TV", Protocol::Nec, 4, lg, std::size(lg)},
    {"Sony TV", Protocol::Sony12, 1, sony, std::size(sony)},
    {"Panasonic TV", Protocol::Kaseikyo, 8, panasonic, std::size(panasonic)},
    {"TCL TV 65C635K", Protocol::Rca, 15, tcl, std::size(tcl)},
    {"Midea AC MP12SVKBA3RCM", Protocol::Nec, 0xff01, midea, std::size(midea)},
    {"Honeywell C152", Protocol::Nec, 1, honeywell, std::size(honeywell)},
    {"Epson EB", Protocol::Nec, 0x5583, epson, std::size(epson)},
    {"Yamaha HTR-3063", Protocol::Nec, 0x7a, yamaha, std::size(yamaha)},
    {"RGB LED", Protocol::Nec, 0xef00, rgb, std::size(rgb)},
};
} // namespace preset
} // namespace ui
