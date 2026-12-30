# CardPilot

**English** | [简体中文](docs/README.zh-CN.md) | [繁體中文](docs/README.zh-TW.md) | [Italiano](docs/README.it.md) | [Français](docs/README.fr.md) | [Português](docs/README.pt.md)

![banner](docs/images/banner.png)

Turn an **M5Stack Cardputer Adv** into a pocket keyboard + mouse for any computer,
phone or tablet — over **Bluetooth LE** or **USB-C**.

- ⌨️ **Keyboard** — all 56 keys send standard HID keycodes (even works in BIOS over USB)
- 🖱️ **Tilt mouse** — tilt the device to move the cursor, using the built-in
  accelerometer (arrow-key cursor as fallback)
- 📶 **3 Bluetooth slots** — stay paired with up to 3 devices and hop between them
- ⚙️ **On-device settings menu** — settings saved to the TF card
- **Infrared remote** — ten built-in remotes and a TF card browser for `.ir` files
- Works with Windows / macOS / Linux / Android / iPadOS / iOS

![work1](docs/images/1.jpeg)
![work2](docs/images/2.jpeg)

## Quick start

1. **Flash the firmware** — see [Flashing](#flashing).
2. **Bluetooth (default):** pair `CardPilot` from your device's
   Bluetooth settings. No PIN needed.
3. **Prefer USB?** Hold **BtnA** ~0.7 s to open the menu, pick *Transport → USB*
   (the device reboots), then connect a USB-C **data** cable.
4. Type away. Press **Fn+Space** to switch input mode:
   **Keyboard → Mouse → Keyboard+Mouse**.

The top status bar shows: connection state (`OK` / `ADV`), input mode
(`[KEY]` / `[MOUSE]` / `[K+M]`), `CAPS`, tilt sensitivity `S1–S5`, and battery.

## Input modes

| Mode | Keyboard | Cursor |
| :-- | :-- | :-- |
| **Keyboard** | all keys type | off |
| **Mouse** | keys become mouse controls | tilt to move — **hold any key to move** (clutch) |
| **Keyboard+Mouse** *(default)* | all keys type | tilt always on, paused while typing |

### Mouse mode keys

Laid out like arrow keys on `; , . /`:

| Key | Action |
| :-- | :-- |
| `,` / **Enter** / **BtnA** | left button |
| `/` | right button |
| `m` | middle button |
| `;` / `.` | wheel up / down |
| any other key (hold) | clutch — cursor moves only while held |

### Keyboard+Mouse mode extras

| Key | Action |
| :-- | :-- |
| **BtnA** short press | left click |
| `Opt` + `,` / `/` / `m` | left / right / middle button |
| `Opt` + `;` / `.` | wheel up / down |
| `Opt` quick tap | one GUI/Win/Cmd key tap |

> While held, `Opt` acts as the local mouse prefix and is **not** sent to the host.
> For GUI-key combos (e.g. Win+C), use **Keyboard** mode, where `Opt` is a normal
> GUI modifier.

### Arrow-key cursor

Used when you set *Cursor source = arrows* in the menu, or automatically if the
motion sensor fails. Mouse mode only:

| Key | Action |
| :-- | :-- |
| `;` `,` `.` `/` | move up / left / down / right (accelerates while held) |
| `j` / `k` | left / right button |
| `u` / `n` | wheel up / down |
| **Enter** / **BtnA** | left button |

## Fn layer

Modifiers: `Ctrl`, `Shift` (Aa), `Alt`, `Opt` = GUI/Win/Cmd. `Fn` is local and
never sent to the host.

| Key | Fn layer | | Key | Fn layer |
| :-- | :-- | :-- | :-- | :-- |
| `` ` `` | Esc | | `u` | PgUp |
| `1` … `9`, `0` | F1 … F9, F10 | | `i` | Insert |
| `-` / `=` | F11 / F12 | | `p` | PrintScreen |
| Backspace | Delete | | `a` | CapsLock |
| `e` | End | | `d` | PgDn |
| `h` | Home | | `;` | ↑ |
| `,` / `.` / `/` | ← / ↓ / → | | Space | switch input mode |

Everything else types its printed symbol (US layout; the host's layout applies).

## Settings menu

Hold **BtnA** ~0.7 s to open/close (input to the host is paused while open).
Navigate with `;` up, `.` down, **Enter** select, `` ` `` / **Backspace** back.

| Item | What it does |
| :-- | :-- |
| **Transport** | BLE / USB (saves and reboots) |
| **Language** | Press Enter to cycle the display language. The choice is saved automatically. The keyboard keeps its US layout. |
| **BLE host slot** | Press Enter to cycle 1 → 2 → 3 → 1. Each slot has its own Bluetooth identity. In USB mode this selects the slot for the next BLE session. |
| **Clear pairing** (BLE) | removes the bonds of **all 3 slots** — also remove the device on the hosts |
| **IR remote** | [Control an appliance](#infrared-remote) with the built-in IR emitter |
| **Fn+V dictation** | [Choose the host shortcut](#host-dictation) |
| **USB microphone** | Hold Fn+V to talk through the Cardputer |
| **Sensitivity** | tilt cursor speed, 1–5 |
| **Clutch mode** | default / hold-to-move / hold-to-freeze / always-on |
| **Cursor source** | tilt / arrow keys |
| **Recalibrate tilt** | hold your preferred neutral pose still for ~1 s |
| **Brightness** | screen backlight, 20-100% in 20% steps (default 80%) |
| **Orientation** | Auto (default) flips the display 180° after a steady tilt for 0.4 s. Flat or sideways, it keeps the last orientation. Normal and Flipped lock the display. |
| **Device name** | cycles presets (free text: edit the settings file) |
| **About** | version + settings backend |

Settings are stored in **`/kbmouse/settings.txt`** on the TF card (plain
`key=value`, safe to hand-edit), with fallback to internal flash when no card
is present.

On upgrade, the default Bluetooth name changes to `CardPilot`. Custom names are preserved.

The display starts in English (`language=en`) unless you have saved another language. Press **Enter** on **Language** to cycle through the six options. Closing the menu saves pending changes immediately. You can also set `language` to `zh-CN`, `zh-TW`, `fr`, `it` or `pt` in the settings file.

## Infrared remote

Hold **BtnA** and select **IR remote**. The device list shows the edition and the total number of embedded files. Select **Browse library** to open categories, brands and models, or pick the SD folder or one of ten presets. Use `;` / `.` to select, `,` / `/` to change pages and **Enter** to open without transmitting. No computer, pairing or TF card is needed for the built-in library. HID stays paused while the menu is open.

| Key | Remote | Library or TF card browser |
| --- | --- | --- |
| `,` / `/` | Previous / next preset, or return from a file to presets | Previous / next page |
| `;` / `.` | Select a command | Select a folder or file |
| **Enter** | Send the selected command once | Open the selection without transmitting |
| **1–9** | Send the corresponding numbered command | — |
| **Tab** | Browse `/infrared/` | Return to devices |
| **Backspace** | Return to devices or the file list | Erase a filter character or go up one level |

Presets cover Samsung, LG, Sony, Panasonic and TCL TVs, a Midea air conditioner, a Honeywell fan, an Epson projector, a Yamaha receiver and RGB lights. Compatibility varies by model. “Sent” indicates local transmission only. The built-in emitter cannot learn codes.

For more models, copy individual [Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB) folders into `/infrared/` or reuse a [Bruce infrared folder](https://github.com/BruceDevices/firmware/tree/main/sd_files/infrared). See [models, supported protocols and limits](docs/infrared.md).

**B** also opens the offline library. The header shows the current position and total matches in this folder. Type letters or digits to filter, use Backspace to erase a character, or the backtick to go up. Open a built-in file and press **F** to save one favorite in internal storage. Press **F** in the device list or on a preset to recall it. Large remotes are split into parts, giving 2,129 browsable files in Curated and 10,648 in Standard.

**Curated** includes 2,013 source remotes and retains the default two-slot partition table. **Standard** includes all 8,859 readable source remotes, including the batch-converted collection. Its standalone image uses one 7 MiB app partition. Both work offline. Back up local data before switching layouts. For M5Launcher use only the matching `-app.bin` and check available contiguous space. The full image replaces the bootloader and partition table.

## Host dictation

**Auto** is the first option after Off. On USB, the firmware estimates Windows, Mac or Android from enumeration requests. Linux can look like Android. Check the bottom of the screen before pressing **Fn+V**. A question mark means no shortcut will be sent. Use **Fn+C** while connected to cycle through Windows, Mac, Android and automatic detection. USB overrides reset on disconnect or suspend. BLE remembers your **Fn+C** choice separately for each slot, starting with no selection. Clearing pairings resets these choices. Mac still requires a custom shortcut.

In Settings → **Fn+V dictation**, press Enter to select Windows (Win+H), Mac/Custom (Ctrl+Shift+D), ChromeOS (Launcher+D), Android (Dictation key) or Off (default). Enable dictation on the host and assign the matching shortcut for Mac/Custom. In keyboard or combo mode focus a text field, press **Fn+V** once, and speak into the host microphone. The host handles recognition and permissions. Android 16 introduced [KEYCODE_DICTATE](https://developer.android.com/reference/android/view/KeyEvent#KEYCODE_DICTATE). Support depends on the device and input method. Previously paired BLE hosts may need to pair again for the new Consumer Control report.

**Optional USB microphone** is off by default. Enable it in Settings and confirm with Enter. USB mode restarts to add a mono 16 kHz USB audio input. Select it on the host. Hold **Fn+V** in keyboard or combo mode and speak when **MIC USB** appears. Releasing either key stops board capture. End the host's dictation session separately if needed. For manual activation, leave Fn+V dictation off, tap the microphone on the host, then hold **Fn+V** to send audio. Android needs USB host mode and USB audio support. Check the actual audio source in the target app. BLE sends only the shortcut.

## Flashing

### Pre-built images

A pushed `vX.Y.Z` tag runs the native tests and publishes all four images to [Releases](https://github.com/FelixJI/CardPilot/releases) after a successful build. The Settings footer and About show the firmware version and edition. Local packages built with `make release` in a Git checkout show `dev-<revision>`. Direct PlatformIO builds default to `dev`. To build all four images locally, use an active Python 3.13 virtual environment, GNU Make and a C++17 compiler.

```bash
python -m pip install -r requirements-build.txt
make test
make release
```

builds all four distribution images into `release/`:

| File | How to flash |
| :-- | :-- |
| `CardPilot-curated-full.bin` | write at offset **0x0** with esptool / M5Burner |
| `CardPilot-standard-full.bin` | write at offset **0x0** with esptool / M5Burner |
| `CardPilot-curated-app.bin` | copy to the TF card and install from [M5Launcher](https://bmorcelli.github.io/Launcher/) |
| `CardPilot-standard-app.bin` | copy to the TF card and install from [M5Launcher](https://bmorcelli.github.io/Launcher/) |

```bash
esptool --chip esp32s3 write-flash 0x0 release/CardPilot-curated-full.bin
```

### Build from source (PlatformIO)

```bash
pio run -e cardputer-adv            # build
pio run -e cardputer-adv-standard   # Standard
pio run -e cardputer-adv -t upload  # flash over USB
pio test -e native                  # unit tests (no hardware needed)
```

If the USB port doesn't show up (first flash / broken firmware), enter download
mode: power off → hold **G0/BtnA** → connect USB → release.

**M5Launcher notes:** settings live on the TF card, so they survive switching
firmwares; BLE pairings may be lost when switching — re-pair afterwards. This
firmware never touches **G5** and never erases the whole NVS.

## Tips & troubleshooting

- **The screen turns off after 20 s of inactivity** to save power — any key, click
  or tilt movement wakes it instantly. Input keeps working while the screen is off.
- **Keep the device still for ~1 s at boot** — it captures the neutral pose
  (the screen shows *CALIBRATING*). Whenever cursor movement engages, the pose
  at that moment becomes the new center, so the cursor never drifts on its own.
- **Mouse pointer on iPhone/iPad:** enable
  **Settings → Accessibility → Touch → AssistiveTouch**. The keyboard works out
  of the box.
- **Bluetooth stopped working after re-pairing?** Remove the device from the
  host's Bluetooth list, use *Clear pairing* in the menu, and pair again.
- **Motion sensor not detected?** The firmware switches to the arrow-key cursor
  automatically and says so on screen.
- **Tilt direction reversed on your hardware?** Adjust `rollSign` / `pitchSign`
  in `src/core/mouse_engine.h`.
- **Re-flashing always works:** the USB port stays a serial console in both
  transports — no boot-button dance needed. In USB transport the device is a
  composite `CDC + HID keyboard + HID mouse` and types in BIOS/UEFI.

## Credits

CardPilot is based on [Cardputer-Keyboard-Mouse](https://github.com/jayden-sudo/Cardputer-Keyboard-Mouse) by Jayden, released under the [MIT License](LICENSE). FelixJI maintains this fork.
