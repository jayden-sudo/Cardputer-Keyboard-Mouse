# Infrared remote compatibility

[Controls](../README.md#infrared-remote) · [简体中文](README.zh-CN.md#红外遥控)

The [Cardputer Adv pin map](https://docs.m5stack.com/en/core/Cardputer-Adv) assigns GPIO 44 to IR TX. The firmware uses the existing [Arduino-IRremote](https://github.com/Arduino-IRremote/Arduino-IRremote) dependency and its hardware PWM. The device sends only when a command is pressed. Sony uses three frames per press. The display reports local transmission, with no acknowledgement from the appliance.

## Built-in profiles

The command values come from [Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB/tree/677dcea60a8bcfb4071062bbb6bf518768505628) (CC0-1.0). Paths below are relative to that snapshot. Each preset exposes a subset of the original buttons.

| Profile | Commands | Reference files |
| --- | --- | --- |
| Samsung TV | Power, volume, mute, channels, source | `TVs/Samsung/Samsung_TV_Full.ir` |
| LG TV | Power, volume, mute, channels, source | `TVs/LG/LG_C1.ir` |
| Sony TV | Power, volume, mute, channels, source | `TVs/Sony/Sony_Bravia.ir`, `TVs/Sony/Sony_Bravia_K-65XR70M2.ir` |
| Panasonic TV | Power, volume, mute, channels | `TVs/Panasonic/N2QAYB001109.ir` |
| TCL TV | Power, volume, mute | `TVs/TCL/TCL_65C635K.ir` |
| Midea AC | Power, temperature, mode, fan speed, swing, timer | `ACs/Midea/Midea_MP12SVKBA3RCM.ir` |
| Honeywell fan | Power, speed, swing, timer | `Fans/Honeywell/Honeywell_Fan_C152.ir` |
| Epson projector | Power, volume, source search, freeze | `Projectors/Epson/Epson_EB-Series.ir` |
| Yamaha receiver | Power, volume, mute | `Audio_and_Video_Receivers/Yamaha/Yamaha_HTR3063.ir` |
| RGB LED | On, off, brightness, red, green, blue, white | `LED_Lighting/Unknown/RGB.ir` |

## Offline library

Open **IR remote** and select **Browse library** at the top of the device list, or press **B**. Each screen shows six entries. Use `,` and `/` to turn pages and **Enter** to open a category, brand or model. The header shows the position and total matches in the current folder. Type letters or digits to narrow the selection. Open a file and press **F** to save it as the single favorite in NVS. Press **F** in the device list or on a preset to recall it. The bookmark stores a path, so a favorite under `_Converted_/` needs the Standard edition.

Both editions embed data from the [same CC0-1.0 snapshot](https://github.com/Lucaslhm/Flipper-IRDB/tree/677dcea60a8bcfb4071062bbb6bf518768505628). Curated omits `_Converted_/`. Standard includes every source retained by the packer. Large files are split at button boundaries. The counts below describe parseable commands, with no guarantee of compatibility with a particular appliance.

| Edition | Source files | Browsable files | Buttons | Embedded bytes |
| --- | ---: | ---: | ---: | ---: |
| Curated | 2,013 | 2,129 | 36,885 | 1,234,925 |
| Standard | 8,859 | 10,648 | 291,170 | 4,373,225 |

The firmware reads the directory directly from flash and expands one zlib block at a time, up to 16 KiB for Curated or 32 KiB for Standard. Normal builds use the checked-in `assets/*/remotes.bin` files. To regenerate both, save the [source ZIP](https://github.com/Lucaslhm/Flipper-IRDB/archive/677dcea60a8bcfb4071062bbb6bf518768505628.zip) as `Flipper-IRDB.zip`. From the repository root, use Python 3.10+ and a C++17 compiler. On Windows, append `.exe` to both occurrences of `ir_validate` below.

```sh
mkdir -p .pio
g++ -std=c++17 -O2 tools/ir_validate.cpp src/core/ir_remote.cpp -o .pio/ir_validate
python tools/pack_ir.py Flipper-IRDB.zip .pio/ir_validate
```

## TF card

Copy `.ir` files or folders under `/infrared/` before powering on. For example, use `/infrared/TVs/Xiaomi/Xiaomi_TV.ir`. The browser uses the same folder layout as [Bruce](https://github.com/BruceDevices/firmware/tree/main/sd_files/infrared). For models listed by [Pult](https://github.com/pitkadev/pult), use the original Flipper-IRDB files. Pult's indexed `.dat` format is not supported.

- Supports [Flipper v1](https://developer.flipper.net/flipperzero/doxygen/infrared_file_format.html) and the `Bruce IR File` v1 header. Parsed formats include NEC, NECext, Samsung32, SIRC, SIRC15, SIRC20, Kaseikyo, RC5, RC5X, RC6 and RCA. The Kaseikyo and RCA field mappings were checked against [Pult's encoder](https://github.com/pitkadev/pult/blob/v1.0.0/firmware/src/ir.cpp).
- Raw signals use a 30–60 kHz carrier rounded to the nearest kHz and IRremote's fixed duty cycle. A button may contain 3–1,024 positive durations in microseconds, starting with a mark. Each mark is limited to 20 ms and the whole command to 500 ms. Sending is synchronous while the keyboard and mouse are paused.
- Each file can be up to 24 KiB. The device keeps up to 64 usable buttons, 31 bytes per button name and 4,096 raw durations in total. It skips invalid or unsupported records. If necessary, split files at `name:` boundaries and keep the two header lines in each part.
- Use up to eight directory levels below `/infrared/`, 95 bytes per file or directory name and 223 bytes for the absolute path. Short, distinctive names are easier to browse on the display.

Try a model-specific profile when only some keys work. Some air conditioners send a full state in each signal. A captured command can change temperature, fan speed and mode together.
