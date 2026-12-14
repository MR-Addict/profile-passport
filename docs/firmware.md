# 工牌固件

适用设备为 FoloToy AI Passport，ESP32-C3、8 MB Flash、240 × 320 屏幕。下列命令在仓库根目录的 Bash 中运行。

## 构建

先激活支持 ESP32-C3 的 ESP-IDF 5.5.3 环境，准备 C++17 编译器和 Ninja。首次构建会下载依赖。

```bash
./firmware/tools/build.sh
IMAGE=firmware/build/FoloToy-AI-Passport-full.bin
SHA=$(shasum -a 256 "$IMAGE" | cut -d ' ' -f 1)
echo "$SHA"
```

构建不会写入设备。保留 `firmware/build/firmware/<SHA-256>/` 中的归档，并记下实际刷入的镜像摘要，供下次升级使用。

## 选择刷写方式

关闭占用串口的程序，按实际设备修改 `PORT`。核对目标为 ESP32-C3 和 8 MB Flash 后再继续。

```bash
source firmware/tools/env.sh
PORT=/dev/cu.usbmodem101
python3 -m esptool --chip esp32c3 --port "$PORT" flash_id
```

### 已有 CAEL，保留配对和设置

需要在机版本和新版本的本机构建归档。`OLD` 是在机版本的完整镜像摘要。检查和写入都会重启工牌。

```bash
read -r -p '在机完整镜像 SHA-256 > ' OLD
./firmware/tools/upgrade.sh "$PORT" "$OLD" "$SHA" --check
```

仅在检查通过后执行写入。

```bash
./firmware/tools/upgrade.sh "$PORT" "$OLD" "$SHA" --write
```

工具核对引导程序、分区表和在机应用，只写入 `0x10000` 的应用分区，保留 NVS。校验失败时请检查串口与归档，勿用完整刷写绕过检查。

### 首次完整安装

**从 `0x0` 写入完整镜像将替换原固件、引导和分区表，清除配对与设置。** 确认可以覆盖原内容后运行。

```bash
./firmware/tools/flash.sh "$PORT" "$SHA"
```

刷写完成后按[快速开始](../README.md#快速开始)连接 Mac。恢复原厂固件请参考 [FoloToy 恢复指南](https://ai-passport.folotoy.cn/guides/restore-factory-firmware/)，请勿公开机背二维码的完整链接。

## 显示与运行检查

屏幕按 20 行分片，两个 DMA 缓冲区轮换。普通动作只绘制顶部 220 行，传输的像素数据从每帧 153,600 字节降至 105,600 字节。唤醒、切页、字标变化和全局过渡按需整屏刷新。正常亮屏时空闲目标为 8 fps，动作目标为 20 fps。低电量会降低刷新率和粒子数量，熄屏时停止绘制。

[局部刷新逐帧对照](media/Refresh.mp4) · [蓄力时的对比图](media/refresh.png)

运行 `./scripts/refresh.sh` 会逐帧比较 3.2 秒内的 64 幅 RGB565 画面。两侧每格代表 20 行，亮色为本帧写入，暗色为沿用上帧。首帧更新整屏，随后 63 帧局部更新，像素载荷共减少 3,024,000 字节（30.76%），未计 SPI 协议开销。

运行 `./scripts/test.sh` 可检查四时段的保留画面与逐帧全屏渲染是否一致，并回放按键、低电量、连发、离线、跨日和待机。真机观察使用以下命令，期间保持 USB 连接并避免其他程序占用同一串口。

```bash
mkdir -p out
caffeinate -i python3 firmware/tools/observe.py "$PORT" --seconds 3635 > out/soak.jsonl
python3 scripts/soak-report.py out/soak.jsonl --require-hour --report out/soak.md --replay out/soak.html
```

报告按首尾健康记录间的设备时间验收连续一小时。用浏览器打开 `out/soak.html` 可离线回看每个区间的帧率、绘制耗时和可用堆。按键指标需要实按，记录从消抖确认至对应帧最后一片 SPI 传输完成的时间。观察程序只保存白名单事件和数值，不保存原始串口内容。

## 来源与许可

- 屏幕、按键、音频、电量计、分区和镜像校验工具来自 [FoloToy AI Passport](https://github.com/FoloToy/ai-passport/tree/c1edee11d69904eb9ff5040f368ad4980f40eeb5)，见 [MIT 许可](../firmware/LICENSE)。
- Motion 驱动来自 [FoloToy 默认固件](https://github.com/FoloToy/ai-passport-default-firmware/tree/b3e3f2b1405688d70f3a21a87acdbf5231c7b2e7)，见[驱动许可](../firmware/components/bsp/LICENSE-motion)。
- 蓝牙使用 ESP-IDF NimBLE，配对参考 [FoloToy 蓝牙桌面伙伴](https://github.com/FoloToy/ai-passport/tree/9f5e2a43b7f8da9dda119174f0286ca8f2485795)。工牌状态通过 [BLE v2](protocol.md) 双向同步。
