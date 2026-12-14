# CAEL 4.1 · 认识我，从一颗像素开始

**我是 Cael，一名喜欢折腾硬件的软件工程师。**

我做过[机械小键盘](https://github.com/MR-Addict/Pi-Pico-MacroPad)、[乒乓球像素屏](https://github.com/MR-Addict/WS2812-LED-Ping-Pong-Board)，也写过[能在浏览器里运行代码的电子书工具](https://github.com/MR-Addict/mdbook-repl)。这一次，我想给自己做一枚会动的工牌。

它有我的数字分身，有一只叫芽芽的小伙伴，还有一架专门用来打招呼的纸飞机。

![来聊聊、专注中、暂时离开、休息一下](docs/media/badge-moods.png)

[认识我，玩玩这枚工牌](https://mr-addict.github.io/profile-passport/) · [20 秒看完工牌的一天](docs/media/CAEL.mp4) · [配乐短片《一纸初光》](docs/media/First-Light.mp4)

## 第一次见面

这枚工牌用 FoloToy AI Passport 改造而成。按一下 OK，Cael 会挥手，芽芽在旁边敬礼、跳起或探头。长按 ▲ 可以送出一架纸飞机，飞过海湾，带回一颗心。

短按 ▼ 翻过来，你会看到「乒乓球怎么当像素」。我曾把 135 颗乒乓球和 135 颗彩灯排成一块屏幕。名片上的两块小灯板也各有 135 个像素。扫码可以[看看这些作品](https://mr-addict.github.io/profile-passport/#works)，也可以到 [GitHub 找我](https://github.com/MR-Addict)。

如果想让访客用手机轻碰就打开网页，可将 `https://mr-addict.github.io/profile-passport/` 写入工牌的 NFC 标签。固件升级不会写入 NFC 标签。

![挥手、纸飞机问候、写着「软件工程师」与「乒乓球怎么当像素」的名片和完成徽章](docs/media/badge-scenes.png)

Codex 完成一个回合，Cael 取出带对勾的小芯片，把它扣进胸前的工牌。薄荷绿的光沿着边框扫过名字，Cael 点头，芽芽跳起。整个动作持续 3.2 秒。连续完成时合并播放，完成数以 Mac 最新快照为准。纸飞机只用来打招呼。

## 快速开始

1. **准备工牌**　按[固件指南](docs/firmware.md)安装或升级。已有 CAEL 的设备优先使用应用区升级，保留配对和设置。
2. **安装 Cael Station**　在 macOS 14 或更新版本上准备好 Xcode 命令行工具和已登录的 Codex CLI。在仓库根目录运行 `./mac/install.sh`，允许蓝牙访问。应用安装到 `~/Applications`，登录时自动启动。
3. **配对**　点击菜单栏的像素工牌，进入[连接管理](docs/media/station-connection.png)，搜索并选择工牌。在 macOS 配对框输入工牌显示的六位数。
4. **接入 Codex**　在 Codex 的 Hooks 设置或 CLI 的 `/hooks` 中审核指向 `cael-codex-hook` 的 `UserPromptSubmit`、`Stop` 和 `Interrupt`。

## 工牌按键

| 按键 | 短按 | 长按 520 毫秒 |
| --- | --- | --- |
| ▲ | 循环切换四种社交状态 | 开始三秒吹气，送出纸飞机 |
| ▼ | 翻到名片背面或回到正面 | 进入[设置](docs/media/badge-settings.png)，在设置里逐级返回 |
| OK | 正面挥手，背面点亮小灯 | 倒转显示[私人仪表](docs/media/badge-dashboard.png)，松开隐藏 |

按下后屏幕边缘亮起。短按在松手时生效，持续按住只会看到对应的长按图标。熄屏时第一按只唤醒。设置中用 ▲ ▼ 选择，按 OK 调整。换电脑时可在「设置 → 蓝牙」中解除配对。

纸飞机的三秒准备时间内，吹气可以改变飞行轨迹，按任意键可以直接蓄满。没有输入也会自动起飞。工牌仅在这三秒内测量音量，采集时静音。离线也能挥手、翻名片和送纸飞机。

<details>
<summary>芽芽藏了一条旅行路线</summary>

翻到名片背面，连续短按三次 OK，每次松手间隔不超过 800 毫秒。网页版可连续点三次背面头像。无限工牌会带你去珊瑚浅湾、云顶空港和星环电台，8.6 秒后回到海湾，中途按 ▼ 可退出。

[看彩蛋短片](docs/media/Journey.mp4) · [沿途风景](docs/media/journey.png) · [角色动作](docs/media/badge-cast.png)

</details>

## Mac 控制面板

<img src="docs/media/station-home.png" width="360" alt="Cael Station 控制面板，使用模拟数据">

打开菜单栏里的 Cael Station，点一下状态就能切换分身。点「纸飞机问候」会让面板和已连接的工牌一起打招呼。完成动画期间收到的问候会等到胸牌亮起后播放。Mac 默认静音，遵循系统的「减弱动态效果」设置。面板只在打开且有动作时刷新动画。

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

交付包位于 `out/CAEL.zip`。用 `./scripts/gallery.sh` 重新生成[图片和视频](docs/media/)（需要 FFmpeg），加 `--stills` 只生成工牌静态图。所有公开预览使用模拟输入。

修改场景后运行 `./scripts/assets.sh` 重新生成字形、海湾和嵌套小屏缓存。名片的公开文案位于 `shared/identity.inc`。若调整主页地址，请同步修改 `scripts/profile-qr.py` 和网页链接，安装 Python 的 `qrcode` 包并运行 `python3 scripts/profile-qr.py` 更新二维码。二维码已预生成，构建时无需联网编码。

[BLE 协议](docs/protocol.md) · [硬件与固件](docs/firmware.md) · [GNU Unifont 字体许可](docs/font-license.txt)

### 网页版工牌

访客可挥手、翻名片、换心情，或送一架纸飞机。互动使用同一套 C++ 像素渲染器，默认静音，离屏暂停。网页只在当前页面模拟互动，无需登录或麦克风权限，不连接实体设备，也无法访问真实工作数据。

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

需要离线演示时，在 `web/` 中运行 `npm run offline`。用浏览器直接打开仓库下的 `out/CAEL-offline.html` 即可试玩，两段短片和渲染引擎都已内嵌。对外发布仍使用 `web/dist/`，访客点击播放后才加载短片。

保持预览服务运行，在另一个终端进入 `web/`，首次运行 `npx playwright install chromium webkit`，再用 `npm test` 检查手机与桌面上的交互、短片播放和静态回退。网页使用本地模拟数据，默认跟随访客时间，再次点选已手动选择的时段可恢复自动模式。

仓库的 **Settings → Pages → Source** 选择 **GitHub Actions**。每次推送到 `main` 都会自动构建并发布网页版，也可在 Actions 中手动运行 **Deploy GitHub Pages**。
