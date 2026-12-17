# 开发指南

下列命令默认在仓库根目录的 Bash 中运行，除非另有说明。构建固件需要 ESP-IDF 5.5.3。

## 构建与测试

```bash
./scripts/test.sh
./mac/build.sh
./firmware/tools/build.sh
./scripts/pack.sh
```

`./scripts/test.sh` 运行 Markdown 链接检查、共享状态机/电源/手势/天气/事件测试、固件主机测试和 Mac 测试。交付包位于 `out/CAEL.zip`；`pack.sh` 只打包项目代码和公开素材，并在包内再次运行 `scripts/check-links.py`。桌面外壳的 3D 源文件位于 `hardware/enclosure/`，生成物写入 `out/enclosure/`，重建方式见[桌面外壳](enclosure.md)。

## 媒体与资源

用 `./scripts/gallery.sh` 重新生成[图片和视频](media/)（需要 FFmpeg）。加 `--stills` 只生成工牌静态图，加 `--badge` 只生成设备媒体而不启动 macOS 测试会话。所有公开预览使用模拟输入。

修改场景后运行 `./scripts/assets.sh` 重新生成字形、海湾和嵌套小屏缓存。名片的公开文案位于 `shared/identity.inc`。若调整主页地址，请同步修改 `scripts/profile-qr.py` 和网页链接，安装 Python 的 `qrcode` 包并运行 `python3 scripts/profile-qr.py` 更新二维码；二维码已预生成，构建时无需联网编码。

## cael-emit

`./mac/install.sh` 会把 `cael-emit` 安装到 `~/Applications/Cael Station.app/Contents/Helpers/cael-emit`。它向 Cael Station 的事件收件箱投入匿名事件，由 Station 在连接且亮屏时转成 BLE `E2` 动画或计入今日完成数；来源与标识只保存为 SHA-256 截断的 16 字节 ID。

```bash
emit="$HOME/Applications/Cael Station.app/Contents/Helpers/cael-emit"
"$emit" start ci build-42      # 开始：E2,4
"$emit" finish ci build-42     # 完成：E2,1，并计入今日完成数
"$emit" interrupt ci build-42  # 中断：E2,2
"$emit" plane                  # 纸飞机问候：E2,3
"$emit" fail deploy "#123"     # CI/构建失败：E2,5
"$emit" celebrate release v4.1 # PR 合并庆祝：E2,6
"$emit" stretch                # 久坐伸展提醒：E2,7
```

`kind` 必填，后两个参数 `source` 和 `id` 可省略；省略 `id` 时自动生成，用于关联同一轮 `start` / `finish` / `interrupt`。也可以把 `cael-emit` 加入 `PATH`。协议字段见 [BLE 协议](protocol.md)。

## 网页版工牌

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
