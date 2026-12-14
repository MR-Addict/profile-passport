# CAEL · 折叠工坊

一枚住着像素工坊的 FoloToy AI Passport 工牌。每当 Codex 完成一个回合，Mac 菜单栏里的芽芽眨一下眼，工牌里的 Cael 接住纸飞机，折成小船放进潮汐湾。

[在线体验折叠工坊](https://mr-addict.github.io/profile-passport/)，无需安装应用或蓝牙配对。将 `https://mr-addict.github.io/profile-passport` 写入工牌的 NFC 标签后，访客可用手机轻碰工牌，按提示打开网页。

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

### 网页版工牌

网页版独立发布，源码位于 Git 仓库的 `web/`，不包含在交付包中。准备好 Node.js 26，首次开发时在仓库根目录安装 [Emscripten SDK](https://github.com/emscripten-core/emsdk) 7.0.5。

```bash
git clone --depth 1 --branch 7.0.5 https://github.com/emscripten-core/emsdk.git .tools/emsdk
.tools/emsdk/emsdk install 7.0.5
```

每次打开新终端后，先激活 SDK，再启动开发服务器。

```bash
node_bin="$(dirname "$(command -v node)")"
.tools/emsdk/emsdk activate 7.0.5
source .tools/emsdk/emsdk_env.sh
export PATH="$node_bin:$PATH"
cd web
npm ci
npm run dev
```

在同一终端按 Ctrl+C 停止开发服务器，运行 `npm run build` 生成 `web/dist/`，再用 `npm run preview` 预览。开发和构建命令都会用 `em++` 将工牌的共享 C++ 代码编译成 WebAssembly。修改 C++ 后需重启开发服务器。

保持预览服务运行，在另一个终端进入 `web/`，首次运行 `npx playwright install chromium webkit`，再用 `npm test` 检查手机与桌面上的交互、短片播放和静态回退。网页使用本地模拟数据，默认跟随访客时间，再次点选已手动选择的时段可恢复自动模式。

仓库的 **Settings → Pages → Source** 选择 **GitHub Actions**。每次推送到 `main` 都会自动构建并发布网页版，也可在 Actions 中手动运行 **Deploy GitHub Pages**。
