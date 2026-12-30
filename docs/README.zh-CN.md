# CardPilot

[English](../README.md) | **简体中文** | [繁體中文](README.zh-TW.md) | [Italiano](README.it.md) | [Français](README.fr.md) | [Português](README.pt.md)

![banner](images/banner.png)

把 **M5Stack Cardputer Adv** 变成一个口袋键鼠,通过 **蓝牙 LE** 或 **USB-C** 连接任何电脑、手机或平板。

- ⌨️ **键盘** — 全部 56 个按键发送标准 HID 键码(走 USB 时连 BIOS 里都能用)
- 🖱️ **体感鼠标** — 利用内置加速度计,倾斜设备即可移动光标(也可退回方向键光标)
- 📶 **3 个蓝牙槽位** — 最多与 3 台设备保持配对,随时切换
- ⚙️ **设备端设置菜单** — 设置保存在 TF 卡上
- **红外遥控** — 内置离线码库和 10 组快捷预设，也能从 TF 卡浏览和发送 `.ir` 遥控码
- 支持 Windows / macOS / Linux / Android / iPadOS / iOS

![work1](images/1.jpeg)
![work2](images/2.jpeg)

## 快速上手

1. **烧录固件** — 见[烧录](#烧录)。
2. **蓝牙(默认):** 在你的设备蓝牙设置中配对 `CardPilot`,无需 PIN。
3. **想用 USB?** 长按 **BtnA** 约 0.7 秒打开菜单,选择 *Transport → USB*(设备会重启),然后接上一根 USB-C **数据**线。
4. 开始打字。按 **Fn+Space** 切换输入模式:**键盘 → 鼠标 → 键盘+鼠标**。

顶部状态栏显示:连接状态(`OK` / `ADV`)、输入模式(`[KEY]` / `[MOUSE]` / `[K+M]`)、`CAPS`、倾斜灵敏度 `S1–S5` 和电量。

## 输入模式

| 模式 | 键盘 | 光标 |
| :-- | :-- | :-- |
| **键盘** | 所有按键正常输入 | 关闭 |
| **鼠标** | 按键变为鼠标控制 | 倾斜移动 — **按住任意键才移动**(离合) |
| **键盘+鼠标** *(默认)* | 所有按键正常输入 | 倾斜始终生效,打字时暂停 |

### 鼠标模式按键

按方向键的布局排在 `; , . /` 上:

| 按键 | 动作 |
| :-- | :-- |
| `,` / **Enter** / **BtnA** | 左键 |
| `/` | 右键 |
| `m` | 中键 |
| `;` / `.` | 滚轮上 / 下 |
| 其他任意键(按住) | 离合 — 只在按住期间移动光标 |

### 键盘+鼠标模式附加操作

| 按键 | 动作 |
| :-- | :-- |
| **BtnA** 短按 | 左键单击 |
| `Opt` + `,` / `/` / `m` | 左 / 右 / 中键 |
| `Opt` + `;` / `.` | 滚轮上 / 下 |
| `Opt` 快速点按 | 发送一次 GUI/Win/Cmd 键 |

> 按住期间,`Opt` 作为本地鼠标前缀键,**不会**发给主机。
> 需要 GUI 组合键(如 Win+C)时,请切到**键盘**模式,此时 `Opt` 是普通的 GUI 修饰键。

### 方向键光标

在菜单中设置 *Cursor source = arrows*,或运动传感器故障时自动启用。仅在鼠标模式下生效:

| 按键 | 动作 |
| :-- | :-- |
| `;` `,` `.` `/` | 上 / 左 / 下 / 右移动(按住会加速) |
| `j` / `k` | 左 / 右键 |
| `u` / `n` | 滚轮上 / 下 |
| **Enter** / **BtnA** | 左键 |

## Fn 层

修饰键:`Ctrl`、`Shift`(Aa)、`Alt`、`Opt` = GUI/Win/Cmd。`Fn` 是本地键,永远不会发给主机。

| 按键 | Fn 层 | | 按键 | Fn 层 |
| :-- | :-- | :-- | :-- | :-- |
| `` ` `` | Esc | | `u` | PgUp |
| `1` … `9`、`0` | F1 … F9、F10 | | `i` | Insert |
| `-` / `=` | F11 / F12 | | `p` | PrintScreen |
| Backspace | Delete | | `a` | CapsLock |
| `e` | End | | `d` | PgDn |
| `h` | Home | | `;` | ↑ |
| `,` / `.` / `/` | ← / ↓ / → | | Space | 切换输入模式 |

其余按键均输入键面印刷的字符(US 布局;实际以主机布局为准)。

## 设置菜单

长按 **BtnA** 约 0.7 秒打开/关闭(菜单打开时暂停向主机发送输入)。
`;` 上移、`.` 下移、**Enter** 确认、`` ` `` / **Backspace** 返回。

| 条目 | 作用 |
| :-- | :-- |
| **连接方式** | BLE / USB(保存并重启) |
| **语言** | 按 Enter 循环切换界面语言，自动保存。键盘仍使用美式布局。 |
| **蓝牙槽位** | 按 Enter 循环切换 1 → 2 → 3 → 1，每个槽位有独立的蓝牙身份。USB 模式下可预选下次使用蓝牙时的槽位。 |
| **清除配对** (BLE) | 清除**全部 3 个槽位**的配对信息 — 记得同时在主机上删除该设备 |
| **红外遥控** | [使用内置发射器控制家电](#红外遥控) |
| **Fn+V 主机听写** | [选择主机听写快捷键](#主机听写) |
| **USB 麦克风** | [按住 Fn+V 使用 Cardputer 收音](#使用-cardputer-麦克风) |
| **灵敏度** | 倾斜光标速度,1–5 |
| **离合模式** | 默认 / 按住移动 / 按住冻结 / 始终开启 |
| **光标控制** | 倾斜 / 方向键 |
| **重新校准** | 以你习惯的中位姿态保持静止约 1 秒 |
| **亮度** | 屏幕亮度,20%-100%,步进 20%(默认 80%) |
| **屏幕朝向** | 默认自动。将设备倒过来竖起并保持约 0.4 秒，画面翻转 180°。平放或侧放时保持原方向，也可选正向或倒置来锁定朝向。 |
| **设备名称** | 循环切换预设名称(自定义名称:直接编辑设置文件) |
| **关于** | 版本 + 设置存储后端 |

设置保存在 TF 卡的 **`/kbmouse/settings.txt`**(纯文本 `key=value`,可放心手动编辑);未插卡时退回内部 flash 存储。

升级后，默认蓝牙名称会改为 `CardPilot`，自定义名称保持不变。

首次启动默认显示英语（`language=en`）。在 **Language（语言）** 上按 **Enter** 循环切换，退出菜单时立即保存尚未写入的设置。下次启动会恢复已保存的语言。也可在配置文件中将 `en` 改为 `zh-CN`、`zh-TW`、`fr`、`it` 或 `pt`。

## 红外遥控

长按 **BtnA** 约 0.7 秒，选择 **红外遥控**。设备列表顶部显示版本和内置文件总数。第一项 **浏览内置码库** 按类别、品牌、型号逐层打开，第二项打开 TF 卡，后面是 10 组快捷预设。用 `;` / `.` 选择，`,` / `/` 翻页，**Enter** 打开。浏览和选择设备不会发射。内置库无需配对、连接主机或插卡。遥控期间暂停向主机发送键鼠输入。

| 按键 | 遥控页 | 码库或 TF 卡浏览页 |
| --- | --- | --- |
| `,` / `/` | 切换内置预设，或从文件回到内置预设 | 上一页 / 下一页 |
| `;` / `.` | 上下选择命令 | 上下选择文件或目录 |
| **Enter** | 发射一次所选命令 | 打开选项，不发射 |
| **1–9** | 直接发射对应编号的命令 | — |
| **Tab** | 浏览 `/infrared/` | 回到设备列表 |
| **Backspace** | 返回设备列表或文件列表 | 删除筛选字符或返回上一级 |

内置三星、LG、索尼、松下和 TCL 电视，以及美的 MP12SVKBA3RCM 空调、霍尼韦尔 C152 风扇、爱普生 EB 投影仪、雅马哈 HTR-3063 功放和 RGB 灯预设。同品牌不同型号可能使用不同码组。“已发射”仅表示本机完成发送。内置硬件没有红外接收和学习功能。

**扩展码库**可直接使用 [Bruce 的 infrared 目录](https://github.com/BruceDevices/firmware/tree/main/sd_files/infrared)，也可以从 [Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB) 按型号选取文件。例如，将小米电视文件放在 TF 卡的 `/infrared/TVs/Xiaomi/Xiaomi_TV.ir`，插卡开机后在遥控页按 **Tab**，逐层打开该文件。有些空调按键会同时设置模式、温度和风速，请核对命令名称再发送。

支持 Flipper 和 Bruce 的 v1 文件，单文件最多 24 KiB、64 个可用按键。超限的文件可按完整按键分拆，每份保留文件头。详见[支持协议与容量限制](infrared.md)。

**B** 也可直接进入内置码库。右上角显示当前序号和本目录的匹配总数，每页显示六项。输入字母或数字筛选当前目录，反引号返回上一级。例如依次打开 `TVs → Xiaomi → Xiaomi_TV.ir`。在内置文件中按 **F** 收藏，在设备列表或预设页按 **F** 调出。机内保留一份收藏，重新收藏会覆盖上一份。

**精选版 Curated** 内置 2,013 份源文件，分拆后可浏览 2,129 份文件，保留默认双槽分区。**标准版 Standard** 内置全部 8,859 份可读源文件，分拆后可浏览 10,648 份文件，包含批量转换库，独立烧录时使用单个 7 MiB 应用分区。两版都能免卡使用。切换布局前请备份数据。M5Launcher 仅使用对应的 `-app.bin`，安装前确认连续可用空间。完整镜像会覆盖启动器和分区表。

## 主机听写

在主机上启用听写。在设置菜单的 **Fn+V 主机听写** 上按一次 Enter 从默认关闭切换到 **自动**，继续按可选固定系统。退出菜单，在键盘或键鼠组合模式下查看屏幕底部，确认系统后聚焦文本框，按一次 **Fn+V** 触发听写。

- **USB 自动** 根据枚举时的请求推测 Windows、Mac 或 Android。Android 和 Linux 可能显示相同结果。出现 `?` 时不会发送快捷键。按 **Fn+C** 依次选择 Windows、Mac、Android、恢复自动。USB 断开或挂起后恢复自动。
- **蓝牙自动** 按蓝牙槽位记忆系统。首次连接用 **Fn+C** 选择，再按到 `?` 可清除该槽位的选择。清除配对会同时清除三个槽位的听写选择。
- **固定系统** 优先使用下表配置，不随连接或槽位变化。Mac 在自动和固定模式下都要先绑定快捷键。

| 选项 | 发给主机的快捷键 | 主机设置 |
| --- | --- | --- |
| Windows | Win+H | [语音输入](https://support.microsoft.com/en-us/windows/hardware/input-devices/open-the-dictation-toolbar)，光标放进文本框 |
| Mac/Custom | Ctrl+Shift+D | 在 [macOS 键盘设置](https://support.apple.com/en-euro/guide/mac-help/mh40584/27/mac/27) 或其他主机的听写工具中手动绑定该组合 |
| ChromeOS | Launcher+D | 启用[无障碍听写](https://support.google.com/chromebook/answer/12001244) |
| Android | HID 听写键 | Android 16 起公开 [KEYCODE_DICTATE](https://developer.android.com/reference/android/view/KeyEvent#KEYCODE_DICTATE)，需系统和输入法支持 |

默认使用主机麦克风。识别、权限和网络使用由主机控制。

### 使用 Cardputer 麦克风

1. 切换到 USB 连接。在设置菜单中选择 **USB 麦克风**，按 Enter 确认。USB 模式下会保存并重启，蓝牙模式下保存到下次使用 USB 时生效。默认关闭。
2. 在主机上选择 Cardputer 的 USB 音频输入。Android 设备需支持 USB 主机模式和 USB 音频，实际音源由系统及输入法决定。建议先用录音应用确认声源。
3. 在键盘或组合模式下，按住 **Fn+V**，看到 **MIC USB** 后对着 Cardputer 说话。松开任一键即可停止板载收音。主机上的听写会话可能仍在运行，请按需在主机上结束。

USB 麦克风和听写快捷键可独立设置。如果输入法不响应听写键，请将 **Fn+V 主机听写** 设为关闭，手动点击输入法麦克风，再按住 **Fn+V** 送音。蓝牙连接只能发送快捷键，使用主机的音频输入。已配对的蓝牙设备若无法识别新增按键，可尝试取消配对后重新连接。详见[USB、蓝牙与 Android 调研及验证步骤](host-speech-research.zh-CN.md)。

## 烧录

### 预编译镜像

推送 `vX.Y.Z` 格式的标签后，工作流会运行本机测试，构建成功后将四个镜像发布到 [Releases](https://github.com/FelixJI/CardPilot/releases)。设置页底部和「关于」会显示固件版本和码库版本。在 Git 仓库中用 `make release` 打包时显示 `dev-<短提交号>`，直接运行 PlatformIO 默认显示 `dev`。如需自行打包，请激活 Python 3.13 虚拟环境，并准备 GNU Make 和 C++17 编译器。

```bash
python -m pip install -r requirements-build.txt
make test
make release
```

会在 `release/` 目录生成四个发布镜像:

| 文件 | 烧录方式 |
| :-- | :-- |
| `CardPilot-curated-full.bin` | 用 esptool / M5Burner 写入偏移 **0x0** |
| `CardPilot-standard-full.bin` | 用 esptool / M5Burner 写入偏移 **0x0** |
| `CardPilot-curated-app.bin` | 拷贝到 TF 卡,通过 [M5Launcher](https://bmorcelli.github.io/Launcher/) 安装 |
| `CardPilot-standard-app.bin` | 拷贝到 TF 卡,通过 [M5Launcher](https://bmorcelli.github.io/Launcher/) 安装 |

```bash
esptool --chip esp32s3 write-flash 0x0 release/CardPilot-curated-full.bin
```

### 从源码编译(PlatformIO)

```bash
pio run -e cardputer-adv            # 编译
pio run -e cardputer-adv-standard   # Standard
pio run -e cardputer-adv -t upload  # 通过 USB 烧录
pio test -e native                  # 单元测试(无需硬件)
```

如果 USB 端口不出现(首次烧录 / 固件损坏),请进入下载模式:关机 → 按住 **G0/BtnA** → 接上 USB → 松开。

**M5Launcher 说明:** 设置存放在 TF 卡上,切换固件后依然保留;BLE 配对信息在切换固件时可能丢失 — 之后重新配对即可。本固件从不触碰 **G5**,也从不整体擦除 NVS。

## 技巧与故障排查

- **20 秒无操作后屏幕自动熄灭**以省电——任何按键、点击或倾斜移动都会立即唤醒屏幕。熄屏期间输入照常工作。
- **开机后保持设备静止约 1 秒** — 此时会记录中位姿态(屏幕显示 *CALIBRATING*)。此后每次光标移动生效的瞬间,当时的姿态都会成为新的中心,因此光标不会自己漂移。
- **iPhone/iPad 上要用鼠标指针:** 开启**设置 → 辅助功能 → 触控 → 辅助触控(AssistiveTouch)**。键盘则开箱即用。
- **重新配对后蓝牙失灵?** 先在主机的蓝牙列表中删除设备,再在菜单里执行 *Clear pairing*,然后重新配对。
- **检测不到运动传感器?** 固件会自动切换到方向键光标,并在屏幕上提示。
- **你的硬件上倾斜方向反了?** 调整 `src/core/mouse_engine.h` 中的 `rollSign` / `pitchSign`。
- **重新烧录永远可行:** 无论哪种传输模式,USB 端口都保持为串口控制台 — 不需要按住启动键的操作。在 USB 传输模式下,设备是 `CDC + HID 键盘 + HID 鼠标` 复合设备,在 BIOS/UEFI 中也能输入。

## 致谢

感谢 Jayden 以 [MIT 许可证](../LICENSE) 开源 [Cardputer-Keyboard-Mouse](https://github.com/jayden-sudo/Cardputer-Keyboard-Mouse)。CardPilot 在此基础上开发，由 FelixJI 维护。
