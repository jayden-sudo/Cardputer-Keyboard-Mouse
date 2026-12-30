# Cardputer 红外码库的存储、分区与更新

本文记录实现前的调研与容量试算。现已提供精选版和标准版，均可免卡使用。实际内置容量见[码库统计与生成方法](infrared.md#offline-library)，安装方式见[烧录说明](README.zh-CN.md#烧录)。两版均未提供应用内 OTA 更新。

## 同类固件如何存放码库

四个样本都支持扩展码库，未找到把整个 Flipper-IRDB 编入应用、无需文件系统即可使用的实例。下列容量取自各自独立刷写的分区表，启动器安装时另算。

### Ultimate Remote · 结构化内置，TF 卡扩展

- Cardputer ADV 版把 IRDB 转成 C 数据结构，按键存储功能名、协议、设备号、子设备号和命令号，发送时编码。另可从 SD 卡浏览 Flipper `.ir`，收藏存入 NVS。所查提交的 README 列出 636 家厂商、3,366 份内置配置，仓库简介另写 3,498，本文采用 README 的口径。[数据库](https://github.com/geo-tp/Ultimate-Remote/blob/63cf27d208d3bfdee00eb58ddb4a8f2c87d75e78/src/Data/Database.h) · [按键模型](https://github.com/geo-tp/Ultimate-Remote/blob/63cf27d208d3bfdee00eb58ddb4a8f2c87d75e78/src/Models/RemoteCommand.h) · [使用说明](https://github.com/geo-tp/Ultimate-Remote/blob/63cf27d208d3bfdee00eb58ddb4a8f2c87d75e78/README.md) · [仓库简介](https://github.com/geo-tp/Ultimate-Remote)
- 所查源码把两个应用槽分别扩大到 3.5 MiB，SPIFFS 留 896 KiB。内置库随应用更新。这个布局来自该提交，不应反推其他发行版本或应用已实现在线升级。[板级配置](https://github.com/geo-tp/Ultimate-Remote/blob/63cf27d208d3bfdee00eb58ddb4a8f2c87d75e78/platformio.ini) · [分区表](https://github.com/geo-tp/Ultimate-Remote/blob/63cf27d208d3bfdee00eb58ddb4a8f2c87d75e78/partitions_8mb.csv)

### Pult · 独立分发 SD 卡码库

- 项目列出 1,613 个品牌、8,285 个遥控器。`pult-db.zip` 的 4 MB 是下载大小，项目要求 FAT32 卡至少有 64 MB 空闲空间，两者都不能当作解压后的实占容量。[安装说明](https://github.com/pitkadev/pult/blob/7f5f9fdadd8441d37b5d987ea1a2aa88d19be7ef/README.md#L35-L62)
- 构建脚本将 Flipper `.ir` 转成文本记录。`cats.tsv` 和各类别的 `.tsv` 提供目录和索引，按偏移定位 `.dat` 中的型号和按键，信号可用协议参数或原始时序表示。[格式定义](https://github.com/pitkadev/pult/blob/7f5f9fdadd8441d37b5d987ea1a2aa88d19be7ef/tools/mkdb.py#L2-L21)
- 独立刷写只划一个 3 MiB 的 `ota_0` 应用槽，没有第二个应用槽或码库分区。更新时直接将新版数据库解压覆盖 SD 卡的 `/pult`，包内不含用户收藏 `my.tsv`。[分区表](https://github.com/pitkadev/pult/blob/7f5f9fdadd8441d37b5d987ea1a2aa88d19be7ef/firmware/partitions.csv#L1-L5) · [更新说明](https://github.com/pitkadev/pult/blob/7f5f9fdadd8441d37b5d987ea1a2aa88d19be7ef/README.md#L157-L158)

### Bruce · 内置电源码，另读用户文件

- TV-B-Gone 通过常量表内置 NA、EU 和通用电视电源码。自定义遥控器可从 LittleFS 或 SD 卡选择 `.ir`，默认目录为 `/BruceIR`。学习到的按键可另存为 Bruce IR File v1，增补文件无需重编译应用。[内置码表引用](https://github.com/BruceDevices/firmware/blob/2b6ba4d490bfcf94ce2574c6154537dbd5838c3d/src/modules/ir/TV-B-Gone.cpp#L16-L63) · [文件选择](https://github.com/BruceDevices/firmware/blob/2b6ba4d490bfcf94ce2574c6154537dbd5838c3d/src/modules/ir/custom_ir.cpp#L221-L250) · [保存格式](https://github.com/BruceDevices/firmware/blob/2b6ba4d490bfcf94ce2574c6154537dbd5838c3d/src/modules/ir/ir_read.cpp#L485-L525)
- Cardputer 构建使用 8 MiB 分区表，单个 `factory` 应用槽为 4.875 MiB，数据分区为 3 MiB，没有双 OTA 槽。分区标为 `spiffs`，构建配置指定 LittleFS。该区由文件系统共享，不能把全部容量都算给红外库。[板级配置](https://github.com/BruceDevices/firmware/blob/2b6ba4d490bfcf94ce2574c6154537dbd5838c3d/boards/m5stack-cardputer/m5stack-cardputer.ini#L11-L13) · [分区表](https://github.com/BruceDevices/firmware/blob/2b6ba4d490bfcf94ce2574c6154537dbd5838c3d/custom_8Mb.csv#L1-L5) · [文件系统配置](https://github.com/BruceDevices/firmware/blob/2b6ba4d490bfcf94ce2574c6154537dbd5838c3d/platformio.ini#L127)

### BruceIRF 6.1 · 压缩内置，使用时展开

- 这个 Bruce 分支为 Cardputer 选择同样的 4.875 MiB 单应用槽和 3 MiB 数据分区。电视、空调、音响、风扇、灯和投影仪六个文件合成 240,738 字节的 LZ4 压缩数据，索引标注的文本长度合计 984,530 字节。另发的 Full 包列出 836 个红外文件，不能把这个数字算作内置规模。[板级配置](https://github.com/bollgio/BruceIRF/blob/fbb4624c07e854419f553ccb05c812bfd057a2af/boards/m5stack-cardputer/m5stack-cardputer.ini#L11-L13) · [分区表](https://github.com/bollgio/BruceIRF/blob/fbb4624c07e854419f553ccb05c812bfd057a2af/custom_8Mb.csv#L1-L5) · [压缩数据](https://github.com/bollgio/BruceIRF/blob/fbb4624c07e854419f553ccb05c812bfd057a2af/src/modules/ir/ir_embedded_bin.cpp#L1-L4) · [字段定义](https://github.com/bollgio/BruceIRF/blob/fbb4624c07e854419f553ccb05c812bfd057a2af/src/modules/ir/ir_embedded_bin.h#L6-L12) · [六项索引](https://github.com/bollgio/BruceIRF/blob/fbb4624c07e854419f553ccb05c812bfd057a2af/src/modules/ir/ir_embedded_bin.cpp#L12044-L12051) · [发行包清单](https://github.com/bollgio/BruceIRF/blob/fbb4624c07e854419f553ccb05c812bfd057a2af/README.md#L13-L19)
- README 称内置库可脱离 SD 和 LittleFS 使用，但所查版本的 Universal IR 菜单在两者均不可用时会退出。进入菜单时，程序向 `UniversalIR/assets` 补写缺失的 `.ir`，遇到同名文件就跳过。因此需要同时预算应用中的压缩数据和文件系统中的展开空间，升级固件也不会通过这段逻辑自动替换已有同名文件。[README 表述](https://github.com/bollgio/BruceIRF/blob/fbb4624c07e854419f553ccb05c812bfd057a2af/README.md#L44-L45) · [存储选择与展开入口](https://github.com/bollgio/BruceIRF/blob/fbb4624c07e854419f553ccb05c812bfd057a2af/src/modules/ir/universal_ir.cpp#L1693-L1743) · [跳过已有文件与写入逻辑](https://github.com/bollgio/BruceIRF/blob/fbb4624c07e854419f553ccb05c812bfd057a2af/src/modules/ir/ir_embedded_bin.cpp#L12137-L12233)

## M5Launcher 和应用 OTA 的区别

- **独立刷写**时，本仓库的 [PlatformIO 配置](../platformio.ini) 选用 [Arduino-ESP32 3.3.13 默认表](https://github.com/espressif/arduino-esp32/blob/3.3.13/tools/partitions/default_8MB.csv)，两个应用槽各 3.1875 MiB。当前 [主循环](../src/main.cpp) 没有应用自更新流程。标准双槽 OTA 还需要应用下载、写入另一槽并切换启动目标。[Espressif OTA 文档](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/ota.html)
- **通过 M5Launcher 安装**时，启动器负责安装和切换应用，沿用它管理的分区布局。3.1.0 的 Cardputer 配置选择 `custom_8Mb.csv`，启动器及系统区占用到 `0x170000` 之前。按空布局推算，从这里到 `0x800000` 最多有 6.5625 MiB 连续空间。已有应用、数据分区、不同版本和实际分区布局都会改变结果。[板级配置](https://github.com/bmorcelli/Launcher/blob/3.1.0/boards/m5stack-cardputer/platformio.ini) · [默认分区表](https://github.com/bmorcelli/Launcher/blob/3.1.0/support_files/custom_8Mb.csv) · [动态布局算法](https://github.com/bmorcelli/Launcher/blob/3.1.0/src/partition_install_layout.cpp#L129-L153)
- 启动器按 64 KiB 对齐应用空间。独立的 app 镜像可以携带编译进去的码库，若另建文件系统分区，则需单独解决数据交付。启动器能从合并包识别部分文件系统，但仓库现有 [Makefile](../Makefile) 的 app 镜像只复制应用本体，完整镜像也未加入单独的数据镜像。[安装说明](https://github.com/bmorcelli/Launcher/wiki/Explaining-the-project#firmware-formats) · [SD 安装代码](https://github.com/bmorcelli/Launcher/blob/3.1.0/src/sd_functions.cpp) · [对齐常量](https://github.com/bmorcelli/Launcher/blob/3.1.0/src/partition_table_model.h)

## 在本项目上做的容量试算

以当前本地红外版 app 镜像 1,907,792 字节为基线。可用码库来自 [Flipper-IRDB 固定快照](https://github.com/Lucaslhm/Flipper-IRDB/tree/677dcea60a8bcfb4071062bbb6bf518768505628) 中 8,859 份能读出按键的源文件，大文件分拆后为 10,648 个文件。下表统计的是文件数，同一遥控器可能占多个文件。所列压缩大小已估算路径索引，未计入解压器、搜索界面、链接对齐等新增开销。

| 候选内容 | 压缩库 | 加当前 app | 主要取舍 |
| --- | ---: | ---: | --- |
| 排除 `_Converted_/`，保留其余目录，16 KiB 分块 | 1.15 MiB | 2.97 MiB | 2,129 个文件，36,885 个可解析按键，默认应用槽余约 227 KiB |
| 只收录可解析的协议码，16 KiB 分块 | 1.23 MiB | 3.05 MiB | 5,776 个文件，166,378 个按键，缺失原始时序 |
| 全部可用文件，32 KiB 分块并按相同文件内容去重 | 4.00 MiB | 5.81 MiB | 10,648 个路径，291,170 个按键，需扩大独立刷写的应用槽 |
| 上游 9,001 份原文件，32 KiB 分块 | 4.48 MiB | 6.30 MiB | 含当前解析器不支持的文件，空启动器布局对齐后仅余 256 KiB |

**测量方法。** 对本地 `Cardputer-IRDB.zip` 按路径排序，按文件边界组块，使用 zlib 第 9 级压缩。索引每条保存路径、终止符和 8 字节块位置及长度信息，每 8 KiB 压缩一块并计入 12 字节定位开销。上游原文件试算另将超大文件切为 32 KiB 片段。精简方案用 [固件解析器](../src/core/ir_remote.cpp) 在本机读取，计数只代表能解析，尚未逐台验证遥控效果。

只保留协议码会让电视目录从 413 个文件降至 379 个，空调从 213 个降至 52 个，风扇从 160 个降至 39 个。对家电覆盖而言，保留原始时序更有价值。用精简目录做默认版时，建议按需解压一个块，继续走现有解析器，保留 [TF 卡入口](infrared.md)。不需要在内部文件系统再展开整库。

标准版采用单应用分区，内置 8,859 份可读源文件。发布前还需在 BLE 连接和屏幕开启时检查可用堆，并验证启动器安装、重启及红外发射。
