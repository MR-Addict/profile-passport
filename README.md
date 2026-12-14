# CAEL 3.1 · 机械折叠工坊

一枚住着像素工坊的 FoloToy AI Passport 工牌。Codex 开工时，桌面滑开，支架升起。几个任务同时跑，副屏和散热鳍片也会展开。每完成一个回合，Cael 接住纸飞机，机械臂压出折痕。三盏灯亮起，稍停一拍，纸船飞进潮汐湾。

![清晨开工、白昼接纸、黄昏蓄力和星夜试飞](docs/media/mechanics.png)

[看 20 秒机械试飞，含合成音效](docs/media/Mechanics.mp4) · [看工坊的一天](docs/media/CAEL.mp4) · [配乐短片《一纸初光》](docs/media/First-Light.mp4)

[在线体验折叠工坊](https://mr-addict.github.io/profile-passport/)，无需安装应用或蓝牙配对。将 `https://mr-addict.github.io/profile-passport` 写入工牌的 NFC 标签后，访客可用手机轻碰工牌，按提示打开网页。

[昼夜与离线场景](docs/media/badge-scenes.png) · [角色动作](docs/media/badge-cast.png) · [私人仪表](docs/media/badge-dashboard.png)

## 无限工牌

短按 ▼，Cael 举起一枚更小的工牌。跟着镜头潜入珊瑚浅湾，乘飞艇飞过云顶空港，再从星环电台接收返航信号。每一站手里的小屏幕都藏着下一站。8.6 秒后，舱门合拢，再次打开就是此刻的工坊或海上的小船。

![工坊、珊瑚浅湾、云顶空港和星环电台](docs/media/journey.png)

[观看 13 秒实速演示，含原机音效和长按操作](docs/media/Journey.mp4)

再按一次 ▼ 可提前退出。穿越中收到回合完成或 Mac 试飞，会直接接入纸船动画。在网页上点击「无限工牌」即可走同一条路线，按钮下方的灯会随进度点亮。

## 快速开始

1. **准备工牌**　按[固件指南](docs/firmware.md)安装或升级。已有 CAEL 的设备优先使用应用区升级，保留配对和设置。
2. **安装 Cael Station**　在 macOS 14 或更新版本上准备好 Xcode 命令行工具和已登录的 Codex CLI。在仓库根目录运行 `./mac/install.sh`，允许蓝牙访问。应用安装到 `~/Applications`，登录时自动启动。
3. **配对**　点击菜单栏的像素工牌，进入[连接管理](docs/media/station-connection.png)，搜索并选择工牌。在 macOS 配对框输入工牌显示的六位数。
4. **接入 Codex**　在 Codex 的 Hooks 设置或 CLI 的 `/hooks` 中审核指向 `cael-codex-hook` 的 `UserPromptSubmit`、`Stop` 和 `Interrupt`。

## 工牌按键

| 右侧按键 | 轻按 | 长按 |
| --- | --- | --- |
| ▲ | 切换来聊聊、专注中、暂时离开、休息一下 | 开始三秒蓄力，吹气或再按任意键试飞 |
| ▼ | 播放或中止无限工牌 | 打开[设置](docs/media/badge-settings.png)，在设置里逐级返回 |
| OK | Cael 挥手，芽芽敬礼、跳起或探头 | 倒转显示私人仪表，松手隐藏 |

在主画面按键时，屏幕右边缘亮起，持续按住会显示对应功能图标。▼ 在松手时确认短按，按满 520 毫秒直接进入设置。穿越中不叠加按键提示。**熄屏后第一按只唤醒。** 在设置中用 ▲ ▼ 选择，按 OK 调整。换电脑时，在工牌的「设置 → 蓝牙」中解除配对。

想看试飞，长按 ▲ 到蓄力灯亮起，再松手。三秒内可以向麦克风轻吹，也可以再按任意键直接充满。什么都不做也会自动演示。试飞可以离线玩，不依赖体感传感器。麦克风只在这三秒内测量音量，期间工牌静音。开启提示音后可听到蓄力、弹射和落水声。

从接纸到落水再到机构回弹共 3.2 秒。试飞的小船会驶离，真实完成的小船才会留下。连续完成几个回合时，工坊合并播放一次，按最新快照更新船队。公共画面保留姓名和社交状态，精确数据在私人仪表中查看。

## Mac 控制面板

<img src="docs/media/station-home.png" width="360" alt="Cael Station 控制面板，使用模拟数据">

菜单栏图标在连接、工作和完成时变换姿态。点击图标打开 360 pt 面板，点「发纸飞机」即可让面板上的微型工坊和实体工牌一起试飞。手动试飞不计入今日完成数。Mac 端静音，动画遵循系统的「减弱动态效果」设置。

首页可唤醒工牌或让它待机。社交状态、亮度、自动待机和提示音以工牌回报为准。升级本地签名的应用后，macOS 可能再次请求蓝牙权限，授权后即可沿用原配对。

默认空闲 15 分钟降低亮度，30 分钟熄屏。检测到所有显示器关闭 10 秒或锁屏 30 秒也会待机。恢复操作时自动唤醒。蓝牙断开后，10 分钟无按键会熄屏。两项超时可在「齿轮 → 待机设置」调整。

工牌通过加密蓝牙接收时间、额度和匿名工作状态。提示词、代码和账户凭据不会发给工牌。卸载请用齿轮菜单或 `./mac/uninstall.sh`。

## 开发

从仓库根目录运行。构建固件需要 ESP-IDF 5.5.3。

```bash
./scripts/test.sh
./mac/build.sh
./firmware/tools/build.sh
./scripts/pack.sh
```

交付包位于 `out/CAEL.zip`。运行 `./scripts/gallery.sh` 可用模拟数据重新生成[图片和视频](docs/media/)（需要 FFmpeg）。单独生成机械试飞短片和四时段关键帧可运行 `./scripts/mechanics.sh`。短片使用共享渲染器和固件音色，吹气输入为模拟数据，配乐仅用于短片。

修改场景后先运行 `./scripts/assets.sh` 重新生成字体、海湾和嵌套小屏缓存。运行 `./scripts/journey.sh` 可单独生成无限工牌演示。3.1 工牌沿用 Cael Station 3.0 与 BLE v2。

[BLE 协议](docs/protocol.md) · [硬件与固件](docs/firmware.md) · [GNU Unifont 字体许可](docs/font-license.txt)

### 网页版工牌

访客点击「纸飞机」即可试飞。外壳随弹射轻摆，小船落水时水面泛起涟漪，网页内的船数才会增加。互动默认静音，离开画面时暂停。网页的船队仅保留到本页刷新，不接入设备、麦克风、真实工作数据或账户。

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

需要离线演示时，在 `web/` 中运行 `npm run offline`。用浏览器直接打开仓库下的 `out/CAEL-offline.html` 即可试玩，三段短片和渲染引擎都已内嵌。对外发布仍使用 `web/dist/`，访客点击播放后才加载短片。

保持预览服务运行，在另一个终端进入 `web/`，首次运行 `npx playwright install chromium webkit`，再用 `npm test` 检查手机与桌面上的交互、短片播放和静态回退。网页使用本地模拟数据，默认跟随访客时间，再次点选已手动选择的时段可恢复自动模式。

仓库的 **Settings → Pages → Source** 选择 **GitHub Actions**。每次推送到 `main` 都会自动构建并发布网页版，也可在 Actions 中手动运行 **Deploy GitHub Pages**。
