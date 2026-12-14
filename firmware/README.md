# Cael Passport · 设备固件

目标硬件为 FoloToy AI Passport，ESP32-C3、8 MB Flash、240 × 320 RGB565。设备与无界面测试共用 `shared/badge.cpp`。固件从 Flash 直接读取资源，用两个 240 × 20 像素缓冲交替绘制和发送 SPI 数据，占用 19,200 字节 DMA 内存。

## 构建与验证

在本目录执行以下命令。当前 Mac 已在项目的 `.tools` 下配置独立工具链。若迁移到其他机器，请先激活含 C3 支持的 ESP-IDF v5.5.3 环境，准备主机 C、C++17 编译器和 Ninja。首次构建需要从 Espressif 组件库下载锁定的依赖。

```sh
./tools/build.sh --host
./tools/build.sh
```

第二条命令运行主机测试、构建固件、检查分区及每个镜像的合并位置，并核对应用内嵌的 ELF 哈希。交付镜像为 `build/FoloToy-AI-Passport-full.bin`，对应的 ELF、MAP、分段文件和校验清单位于 `build/firmware/<SHA-256>/`。构建不会操作串口。

## 保留配对升级

已有 CAEL 安装且保留原版本的本机构建归档时，先构建新版本，再在本目录执行。将 OLD 换成设备当前版本的完整镜像 SHA-256，见[历史记录](../docs/verification-v1.1.md)。两次命令均会重启设备。请关闭占用串口的程序，确认端口对应要升级的唯一工牌。

```bash
PORT=/dev/cu.usbmodem101
OLD=9282cb67ca17a3bd6513a89dc521026ddff796a6d6de9fb8d38a6beec1dadd03
NEW=$(shasum -a 256 build/FoloToy-AI-Passport-full.bin | cut -d " " -f 1)
./tools/upgrade.sh "$PORT" "$OLD" "$NEW" --check
./tools/upgrade.sh "$PORT" "$OLD" "$NEW" --write
```

升级工具验证两个归档、引导一致性、8 MB ESP32-C3、分区表和设备上的旧应用。仅 --write 会写入 0x10000 的 factory 应用区，随后重新核验应用和分区。不写 NVS，保留绑定及有效偏好。校验未通过时请查明串口、归档或硬件差异，切勿改用完整刷写来绕过。设置修改后留出一秒让设备写入偏好。

## 首次完整安装与恢复

下方命令仅适用于已确认要替换现有玩法的 8 MB ESP32-C3。先核对串口和实际镜像摘要。合并镜像从地址 `0x0` 写入，覆盖原引导程序和分区表，重置 NVS、配对与偏好。不要使用全片擦除。单独的应用镜像只能写入匹配的应用分区。更换玩法后，原厂无线安装入口可能不再可用。需要恢复时可按 [官方恢复指南](https://ai-passport.folotoy.cn/guides/restore-factory-firmware/) 处理，机背二维码的完整链接须保密。

```bash
# 在 bash 中运行，根据本机串口调整 PORT。
source tools/env.sh
PORT=/dev/cu.usbmodem101
python3 -m esptool --chip esp32c3 --port "$PORT" flash_id
SHA=$(shasum -a 256 build/FoloToy-AI-Passport-full.bin | cut -d " " -f 1)
./tools/flash.sh "$PORT" "$SHA"
python3 tools/observe.py "$PORT" --seconds 60
```

连接时，Mac 首次写入受保护特征会触发六位配对码。工牌只接受一个绑定主机。换电脑时在工牌设置中确认解除配对，工牌重启时只清除蓝牙绑定并保留偏好。原主机若仍缓存旧配对，在系统蓝牙设置里忽略此设备后重新连接。协议见 [共享协议](../shared/protocol.md)。

## 熄屏待机

v2 通过 CA11 接收 `P2` 并用 CA12 回报工牌的实际显示状态和偏好。活跃动画目标约 20 FPS，普通空闲约 8 FPS，低亮约 4 FPS。电量不超过 12% 时背光限制为 15%。待机期间，背光 PWM 占空比为零，主循环停止提交 LCD 画面，继续处理按键、时间、蓝牙快照和偏好。空闲轮询间隔约 80 毫秒，按键入队能提前唤醒主循环。恢复时先在暗屏下重绘全部 320 行，等最后一条 SPI DMA 传输完成再按当前亮度策略点亮。重复的待机指令和状态快照不会点亮屏幕。

入睡过渡开始时取消待播和正在播放的提示音，并停止麦克风测量。音频任务在短音频块之间检查取消，关闭编解码器并清除残余播放缓冲。已交给硬件的一小段音频可能需要短暂时间停止。唤醒后需重新触发吹风手势，麦克风才会再次测量音量。设备保持运行，面板、按键和蓝牙仍会耗电。未调用会锁定 GPIO 或拆除按键驱动的深睡眠接口。

## 设备观察

`tools/observe.py` 以 115200 打开指定的 USB Serial/JTAG 串口。它只输出白名单内的统计字段和故障标记。用 `--seconds 3625` 可覆盖至少一小时的设备采样。每约十秒一条记录，`mean_us` 和 `max_us` 覆盖渲染与 SPI 完成等待，包含整屏和局部更新。`ble` 取值 -1、0、1、2 分别对应不可用、关闭、已启用未认证、已认证。`packets` 是通过校验的累计消息数，`battery=-1` 表示探测不到电量。`motion=1` 表示识别并成功初始化 QMI8658A。日志无法确认屏幕观感、实际音量、按键手感或续航。

健康记录包含以下四项显示统计。

| 字段 | 含义 |
| --- | --- |
| `phase` | 当前显示阶段。0 正常，1 入睡过渡，2 熄屏，3 唤醒过渡，4 低亮 |
| `sleeping` | 当前是否熄屏，1 表示已熄屏 |
| `brightness` | 此刻写给背光 PWM 的百分比，范围 0 到 100 |
| `sleep_ms` | 本次统计区间内处于熄屏阶段的毫秒数，按设备单调时钟计算 |

`frames` 只统计已完成传输的画面。切换当期可能同时有绘制和熄屏时间。完整熄屏区间应见 `sleeping=1 brightness=0` 且 `frames`、`mean_us`、`max_us` 均为零。全程熄屏仍可通过观察，亮屏时持续零帧或熄屏时背光非零会计入 `display_faults`。汇总的 `sleep_ms` 覆盖收到的各完整报告区间，第一段可能包含观察启动前的时间。

观察器在本次连接首次收到有效的 `P2` 或状态字段变化时输出 `power_hint`，不记录原因、策略内容或配对码。实际屏幕切换由 `power_normal`、`power_fading`、`power_sleep`、`power_wake` 和 `power_dim` 标记。设备在私人仪表、设置页待机时直接熄屏。验证时可观察熄屏后连续两条健康记录，再唤醒并确认恢复绘制，蓝牙保持认证时 `packets` 应随心跳增加。

`report_read` 表示读取状态，`command_applied` 和 `local_edit` 分别标记远程和实体修改，`report_submitted` 只表示蓝牙栈接受通知。后三者附带设备单调时钟微秒值，可比较同一设备启动周期的事件间隔。端到端耗时还需要核对 Mac 接收记录。

### 在现有安装上复测

关闭其他占用串口的观察器后，在项目根目录的 Bash 终端运行以下命令。观察程序不会发送按键、触发任务、操作闪存或改变配对。每次复测使用独立日志目录。

```bash
source firmware/tools/env.sh
REPORT=$(mktemp -d)
python3 firmware/tools/observe.py /dev/cu.usbmodem101 --seconds 3625 > "$REPORT/health.jsonl" &
WATCH=$!
sleep 1
python3 scripts/latency.py "$REPORT/health.jsonl" --seconds 3620 > "$REPORT/latency.jsonl"
wait "$WATCH"
python3 scripts/soak-report.py "$REPORT/health.jsonl" --latency "$REPORT/latency.jsonl" --require-hour --report "$REPORT/soak.md"
echo "$REPORT"
```

事件延迟测试要求本机 Cael Station 已运行并产生过一次回合计数。它读本应用的匿名计数和工牌传输完成标记，不读取 Codex 聊天。只测稳定性可以跳过 latency.py，并去掉汇总命令中的 `--latency` 和它的参数。

## 来源和许可

- [FoloToy/ai-passport](https://github.com/FoloToy/ai-passport/tree/c1edee11d69904eb9ff5040f368ad4980f40eeb5) 提供屏幕、按键、共享 I²C、电量计、音频 BSP、分区及两个镜像校验工具。保留上游 [MIT 许可](LICENSE)。本项目移除 LVGL 适配，直接绘制 RGB565，音效使用仅输出模式，只有本机手势触发的短时音量检测启用输入，单次采样最长三秒。
- [FoloToy/ai-passport-default-firmware](https://github.com/FoloToy/ai-passport-default-firmware/tree/b3e3f2b1405688d70f3a21a87acdbf5231c7b2e7) 提供 Motion 驱动和两个总线地址，保留[对应许可](components/bsp/LICENSE-motion)。
- 蓝牙连接采用 ESP-IDF NimBLE API 独立实现，参考 [FoloToy 蓝牙桌面伙伴的配对方式](https://github.com/FoloToy/ai-passport/tree/9f5e2a43b7f8da9dda119174f0286ca8f2485795)。本应用使用自己的只写服务和摘要协议。固件不开启 Wi-Fi。
