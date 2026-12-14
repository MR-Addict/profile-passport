# CAEL · 折叠工坊

一枚住着像素工坊的 FoloToy AI Passport 工牌。每当 Codex 完成一个回合，Mac 菜单栏里的芽芽眨一下眼，工牌里的 Cael 接住纸飞机，折成小船放进潮汐湾。

![工坊的昼夜、离线场景和角色动作](docs/media/badge-scenes.png)

[配乐短片《一纸初光》](docs/media/First-Light.mp4) · [36 秒演示](docs/media/CAEL.mp4) · [角色动作](docs/media/badge-cast.png) · [私人仪表](docs/media/badge-dashboard.png)

## 快速开始

1. **准备工牌**　按[固件指南](docs/firmware.md)安装或升级。已有 CAEL 的设备优先使用应用区升级，保留配对和设置。
2. **安装 Cael Station**　在 macOS 14 或更新版本上准备好 Xcode 命令行工具和已登录的 Codex CLI。在仓库根目录运行 `./mac/install.sh`，允许蓝牙访问。应用安装到 `~/Applications`，登录时自动启动。
3. **配对**　点击菜单栏的像素工牌，进入[连接管理](docs/media/station-connection.png)，搜索并选择工牌。在 macOS 配对框输入工牌显示的六位数。
4. **接入 Codex**　在 Codex 的 Hooks 设置或 CLI 的 `/hooks` 中审核指向 `cael-codex-hook` 的 `UserPromptSubmit`、`Stop` 和 `Interrupt`。

## 工牌按键

| 右侧按键 | 轻按 | 长按 |
| --- | --- | --- |
| ▲ | 切换来聊聊、专注中、暂时离开、休息一下 | 出现麦克风图标后三秒内轻吹，也可按键触发 |
| ▼ | 播放或中止无限工牌 | 打开[设置](docs/media/badge-settings.png)，在设置里逐级返回 |
| OK | 打招呼 | 倒转显示私人仪表，松手隐藏 |

在设置中用 ▲ ▼ 选择，按 OK 调整。**熄屏后第一按只唤醒。** 换电脑时，在工牌的「设置 → 蓝牙」中解除配对。

## Mac 控制面板

<img src="docs/media/station-home.png" width="360" alt="Cael Station 控制面板，使用模拟数据">

点击菜单栏图标打开或收起面板。社交状态、亮度、自动待机和提示音以工牌回报为准。首页可以唤醒、待机或发纸飞机。手动发信不计入今日完成数。

默认空闲 15 分钟降低亮度，30 分钟熄屏。检测到所有显示器关闭 10 秒或锁屏 30 秒也会待机。恢复操作时自动唤醒。蓝牙断开后，10 分钟无按键会熄屏。两项超时可在「齿轮 → 待机设置」调整。

工牌通过加密蓝牙接收时间、额度和匿名工作状态。提示词、代码和账户凭据不会发给工牌。吹风互动只在工牌上测量音量。卸载请用齿轮菜单或 `./mac/uninstall.sh`。

## 开发

从仓库根目录运行。构建固件需要 ESP-IDF 5.5.3。

```bash
./scripts/test.sh
./mac/build.sh
./firmware/tools/build.sh
./scripts/pack.sh
```

交付包位于 `out/CAEL.zip`。运行 `./scripts/gallery.sh` 可用模拟数据重新生成[图片和视频](docs/media/)（需要 FFmpeg）。

[BLE 协议](docs/protocol.md) · [硬件与固件](docs/firmware.md) · [GNU Unifont 字体许可](docs/font-license.txt)
