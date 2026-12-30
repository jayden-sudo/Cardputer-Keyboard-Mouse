# Cardputer Adv 的麦克风与主机听写

**USB 适合直接把 Cardputer 作为系统麦克风。蓝牙可以触发主机听写，但通过蓝牙传送板载麦克风音频还需要配套接收程序。** 选择听写按键和选择录音设备是两个独立的操作。主机上的输入法或识别服务决定如何将声音转成文字。

[Cardputer Adv 硬件资料](https://docs.m5stack.com/en/core/Cardputer-Adv)列出 MEMS 麦克风、ES8311 音频编解码器和 ESP32-S3FN8。以下结论依据该型号及项目锁定的依赖，尚未在实机上验证。

## 当前固件的选择

[USB 麦克风驱动](../src/drivers/usb_mic.cpp)和 [Fn+V 输入处理](../src/core/input_router.cpp)分别处理收音和快捷键。两项默认关闭，详见[使用说明](README.zh-CN.md#主机听写)。

- USB 模式启动时先读取设置，然后注册串口、键鼠、消费控制和可选的 UAC1 麦克风。启用或关闭麦克风时重启，让主机重新枚举设备。蓝牙模式保留设置，不注册 USB 音频。
- 板载收音同时要求 USB 已连接、主机已打开输入流且用户按住 Fn+V。使用两个 5 毫秒缓冲区传递单声道 PCM16，采样率 16 kHz。主机保持音频流打开时，松键后只发送静音。进入设置菜单会停止收音，断连后须松开按键再使用。
- 识别程序可能继续录音或选用其他麦克风。屏幕上的 MIC USB 只反映板载采集状态。固件不保存录音，主机如何处理音频由主机及其识别服务决定。

## 自动选择听写键

设置 `dictation=5` 后，USB 模式会观察主机请求字符串描述符时给出的长度。固件通过 [TinyUSB 的状态阶段回调](../src/drivers/hid_usb.cpp)收集线索，等待 250 毫秒后使用[推测结果](../src/core/dictation.h)。它不会依次向主机试发多个组合键。此方法参考了 [QMK 关于 USB 主机识别的说明](https://docs.qmk.fm/features/os_detection)和[请求长度的观察结果](https://github.com/qmk/qmk_firmware/blob/master/quantum/os_detection.c)。USB 切换器、系统版本和缓存都可能影响推测。连续的 255 字节请求只提示 Linux 类主机，固件为此选择 Android 听写键，无法据此确认是手机。

屏幕显示 `Auto ?` 时，按 Fn+V 不会发送快捷键。仍可按住 Fn+V 使用已单独开启的 USB 麦克风。按 Fn+C 手动指定本次连接的系统，切回 Auto 即恢复检测。Mac 选项使用 Ctrl+Shift+D，须先在 [Mac 听写设置](https://support.apple.com/guide/mac-help/use-dictation-mh40584/mac)中绑定。

蓝牙没有这组 USB 请求。自动模式按槽位读取 `ble_voice` 的三个数字，每位分别使用 0（未选）、1（Windows）、2（Mac）或 4（Android）。Fn+C 只改当前槽位，清除配对会一起重置这些记录。手动固定的听写选项保持全局生效。

## 传输方式

| 路径 | 主机如何接收 | 对当前硬件的判断 |
| --- | --- | --- |
| USB Audio Class 1（UAC1） | 系统音频输入设备 | 推荐。可保留键鼠 HID，另加只录音的 USB 接口。[乐鑫音频示例](https://github.com/espressif/arduino-esp32/blob/master/libraries/USB/examples/AudioCard/AudioCard.ino) |
| USB CDC | 串口字节流 | 适合有专用软件的场景。接收端要分离日志与音频、处理帧边界并调用识别服务。[乐鑫 CDC 说明](https://docs.espressif.com/projects/arduino-esp32/en/latest/tutorials/cdc_dfu_flash.html) · [Android USB Host](https://developer.android.com/develop/connectivity/usb/host) |
| 经典蓝牙 HFP 或 LE Audio | 标准蓝牙耳麦 | ESP32-S3 缺少经典蓝牙和 LE Audio 支持，无法走这两条路径。[乐鑫芯片支持表](https://docs.espressif.com/projects/esp-adf/en/latest/solution-center/bluetooth-audio.html) |
| 自定义 BLE GATT | 配套程序订阅通知，重组音频 | 可做原型。系统输入法无法直接把自定义数据特征当作麦克风。还需测试键鼠并发时的延迟和丢包。[Android GATT 通知](https://developer.android.com/develop/connectivity/bluetooth/ble/transfer-ble-data) |

### USB 的兼容性

本项目[构建配置](../platformio.ini)关闭 CDC 自动启动，在[USB 初始化](../src/drivers/hid_usb.cpp)时手动注册 CDC，确保能在 USB 枚举前按设置添加音频接口。[Arduino-ESP32 3.3.13 的音频类](https://github.com/espressif/arduino-esp32/blob/3.3.13/libraries/USB/src/USBAudioCard.h)在全速模式使用 UAC1，可只声明单声道麦克风。上游曾有 [3.3.12 在 Windows 下同时启用 CDC 和麦克风时启动失败的报告](https://github.com/espressif/arduino-esp32/issues/12996)。本机 3.3.13 的[麦克风描述符](https://github.com/espressif/arduino-esp32/blob/3.3.13/libraries/USB/src/USBAudioCardDescriptors.h#L590-L592)已包含关联音频控制与流接口的 IAD，仍应验证 Windows 能同时使用键盘、鼠标、串口和录音设备。

Android 设备需充当 USB 主机，并支持 USB 音频和等时传输。16 kHz、16 位、单声道 PCM 在 Android 5.0 起公开支持的 UAC1 范围内。系统按音频策略选择输入，手机设置、厂商实现及目标应用均需实际核对。先用录音应用确认声源，再单独验证目标输入法。[AOSP USB 数字音频](https://source.android.com/docs/core/audio/usb)

### 蓝牙配套程序的边界

16 kHz × 16 位 × 1 声道等于每秒 32,000 字节，每 20 毫秒产生 640 字节，尚未计入协议开销。若开发 GATT 接收程序，建议按协商后的有效载荷分片，标明帧序号，限制缓存，断开时丢弃未发的录音。只向用户选中的已加密连接发送，避免订阅动作直接触发采集。

Android 13（API 33）起，配套程序可以用 [RecognizerIntent.EXTRA_AUDIO_SOURCE](https://developer.android.com/reference/android/speech/RecognizerIntent#EXTRA_AUDIO_SOURCE) 提供已打开的音频流，并声明采样率、声道和编码。**识别服务不支持时可能自行打开手机麦克风。** 实测时需验证采用的声源。若要在其他应用的当前输入框中插入结果，还需让输入法接收文字，例如通过 [InputConnection.commitText](https://developer.android.com/reference/android/view/inputmethod/InputConnection#commitText(java.lang.CharSequence,%20int)) 提交。

## Android 外接键盘如何启动听写

在支持的 Android 设备上，USB 或 BLE 都可使用 HID Consumer 页 `0x0C` 的听写键 `0x00D8`，发出后释放。Android 内核将其映射为 `KEY_DICTATE`，通用键盘布局将 Linux 键码 586 映射为 `DICTATE`。Android 16（API 36）公开了面向输入框听写的 `KEYCODE_DICTATE`（319）。这三组数值分别属于 HID、内核和 Android 框架。[内核映射](https://android.googlesource.com/kernel/common/+/bfa26ba343c727e055223be04e08f2ebdd43c293) · [AOSP Generic.kl](https://android.googlesource.com/platform/frameworks/base/+/master/data/keyboards/Generic.kl) · [Android KeyEvent](https://developer.android.com/reference/android/view/KeyEvent#KEYCODE_DICTATE)

实际行为取决于设备内核、系统和输入法。[AOSP 快捷键测试](https://android.googlesource.com/platform/frameworks/base/+/dbd1a942bf315274570b99932565a3a4e84f0fcb/services/tests/wmtests/src/com/android/server/policy/KeyGestureEventTests.java)中，Meta+A 打开助手，Meta+H 返回主页。两者都不适合用作通用听写回退。Google 的 [Gboard 语音输入说明](https://support.google.com/gboard/answer/2781851?hl=zh-Hans)只明确了点击软键盘麦克风的操作。旧设备或听写键无响应时，可显示软键盘，在文本框中点击麦克风，并检查[语音输入开关与麦克风权限](https://support.google.com/gboard/answer/9058584?hl=zh-Hans)。

## 实机验证建议

1. 关闭麦克风选项，检查主机听写和普通键鼠输入仍可用，Cardputer 不采集语音。
2. 启用 USB 麦克风，分别在桌面和 Android 上选择或确认输入设备。将手机与 Cardputer 放远，轮流对着两端说不同短语，比较录音和听写的实际声源。
3. 分别经 USB 和 BLE 在 Android 文本框触发听写，记录系统、内核、输入法版本和实际响应。区分返回主页、打开助手、启动听写及最终填入文本。
4. 检查关闭选项、拔线、切换连接和休眠后的采集状态，确认重连时不会回放旧音频。
5. 在三种系统上分别冷插拔 USB，记录屏幕推测和实际听写响应。检查 Fn+C 覆盖、断开重连、切换蓝牙槽位和重启后的选择是否符合预期。
