# CAEL 4.1 · 认识我，从一颗像素开始

**我是 Cael，一名喜欢折腾硬件的软件工程师。**

我做过[机械小键盘](https://github.com/MR-Addict/Pi-Pico-MacroPad)、[乒乓球像素屏](https://github.com/MR-Addict/WS2812-LED-Ping-Pong-Board)，也写过[能在浏览器里运行代码的电子书工具](https://github.com/MR-Addict/mdbook-repl)。这一次，我想给自己做一枚会动的工牌。

它有我的数字分身，有一只叫芽芽的小伙伴，还有一架专门用来打招呼的纸飞机。

![来聊聊、专注中、暂时离开、休息一下](docs/media/badge-moods.png)

[认识我，玩玩这枚工牌](https://mr-addict.github.io/profile-passport/) · [20 秒看完工牌的一天](docs/media/CAEL.mp4) · [配乐短片《一纸初光》](docs/media/First-Light.mp4)

## 亮点互动

这枚工牌用 FoloToy AI Passport 改造而成。按一下 OK，Cael 会挥手，芽芽在旁边敬礼、跳起或探头。短按 ▼ 翻过来，你会看到「乒乓球怎么当像素」；长按 ▲ 可以送出一架纸飞机，飞过海湾，带回一颗心。

![挥手、纸飞机问候、写着「软件工程师」与「乒乓球怎么当像素」的名片和完成徽章](docs/media/badge-scenes.png)

| 按键 | 短按 | 长按 520 毫秒 |
| --- | --- | --- |
| ▲ | 循环切换四种社交状态 | 开始三秒吹气，送出纸飞机 |
| ▼ | 翻到名片背面或回到正面 | 进入[设置](docs/media/badge-settings.png)，在设置里逐级返回 |
| OK | 正面挥手，背面点亮小灯 | 倒转显示[私人仪表](docs/media/badge-dashboard.png)，松开隐藏 |

按下后屏幕边缘亮起，短按在松手时生效，长按图标只在按住时出现；熄屏时第一按只唤醒。设置中用 ▲ ▼ 选择，按 OK 调整。纸飞机准备的三秒内吹气可以改变飞行轨迹，按任意键直接蓄满；没有输入也会自动起飞，采集时静音。

- **天气与节日海湾**　Cael Station 每 45 分钟更新一次天气，海湾会映出晴、多云、雨、雾、雪或风；跨年、冬至和八月的流星夜还有特别氛围。
- **工作提醒**　Codex 完成一个回合，Cael 取出带对勾的小芯片扣进胸牌，动作持续 3.2 秒。连续专注 50 分钟会收到一次热茶伸展提醒。
- **`cael-emit`**　在终端向 Cael Station 投递匿名的开始、完成、中断、纸飞机、失败、庆祝或久坐提醒事件，示例见[开发指南](docs/development.md)。提示词、代码和账户凭据不会发给工牌。
- **旅行彩蛋**　翻到名片背面，连续短按三次 OK（每次松手间隔不超过 800 毫秒）解锁芽芽的旅行路线，8.6 秒后回到海湾，中途按 ▼ 退出；[看彩蛋短片](docs/media/Journey.mp4)。离线也能挥手、翻名片和送纸飞机。

连续完成时合并播放，完成数以 Mac 最新快照为准。纸飞机只用来打招呼。

若想让访客用手机轻碰就打开网页，可将 `https://mr-addict.github.io/profile-passport/` 写入工牌的 NFC 标签。固件升级不会写入 NFC 标签。

## 快速开始

1. **准备工牌**　按[固件指南](docs/firmware.md)安装或升级。已有 CAEL 的设备优先使用应用区升级或片内 Wi-Fi 升级，保留配对和设置。
2. **安装 Cael Station**　在 macOS 14 或更新版本上准备好 Xcode 命令行工具和已登录的 Codex CLI，在仓库根目录运行 `./mac/install.sh`，允许蓝牙访问。
3. **配对**　点击菜单栏的像素工牌，进入[连接管理](docs/media/station-connection.png)，搜索并选择工牌；在 macOS 配对框输入工牌显示的六位数。
4. **接入 Codex**　在 Codex 的 Hooks 设置或 CLI 的 `/hooks` 中审核指向 `cael-codex-hook` 的 `UserPromptSubmit`、`Stop` 和 `Interrupt`。

打开菜单栏里的 Cael Station 可以切换分身、发送纸飞机问候、查看电量与额度，或在「齿轮 → 待机设置」调整超时。首页可唤醒工牌或让它待机；社交状态、亮度、自动待机和提示音以工牌回报为准。默认空闲 15 分钟降低亮度、30 分钟熄屏，检测到显示器关闭或锁屏也会待机，恢复操作时自动唤醒；蓝牙断开后按设置的离线分钟数熄屏。

工牌通过加密蓝牙接收时间、额度和匿名工作状态。提示词、代码和账户凭据不会发给工牌。换电脑时可在工牌的「设置 → 蓝牙」中解除配对。

<img src="docs/media/station-home.png" width="360" alt="Cael Station 控制面板，使用模拟数据">

卸载请用齿轮菜单或 `./mac/uninstall.sh`。

## 文档

- [工牌固件](docs/firmware.md) · 构建、刷写、双 OTA 与 Wi-Fi 升级、传感器和真机观察
- [BLE 协议](docs/protocol.md) · 电源、快照、天气、动画事件与设置字段
- [桌面外壳](docs/enclosure.md) · A 款盲插底座与 B 款全包终端、声学导音槽、导光柱、装配与 BOM
- [开发指南](docs/development.md) · 测试、打包、网页版、媒体生成、`cael-emit` 与二维码
- [GNU Unifont 字体许可](docs/font-license.txt)

[网页版工牌](https://mr-addict.github.io/profile-passport/) · [GitHub](https://github.com/MR-Addict)
