# Cael Station 2.0

菜单栏纸飞机负责读取 Codex、向工牌授时和管理真实设备。[工牌按键与待机](../README.md) · [通信协议](../shared/protocol.md) · [模拟数据面板](../docs/station.png)

## 安装或升级

在 macOS 14 或以上版本准备好 Xcode 命令行工具和已登录的 Codex CLI。从仓库根目录运行 `./mac/install.sh`。程序会完成本机签名，更新 `~/Applications/Cael Station.app`，安装用户级登录项 `~/Library/LaunchAgents/local.cael.station.plist`，只合并自己的三条 Hooks。仅编译请运行 `./mac/build.sh`。

1. 按系统提示允许蓝牙。点击纸飞机 → 齿轮 → 连接管理 → 搜索附近工牌。核对名称后选择。首次绑定时将工牌上的六位数输入 macOS 系统配对框。以后会按已选设备自动连接。
2. 在 Codex 设置的 Hooks 或 CLI 的 `/hooks` 中，确认 `UserPromptSubmit`、`Stop`、`Interrupt` 指向应用内的 `cael-codex-hook`。审核后开启新回合测试。未信任事件时仍可授时和读取额度。
3. 从「待机设置」选择空闲和离线熄屏时间。自动待机总开关跟随工牌。临时常亮一小时会自行到期，演示结束也可以手动取消。

## 同步和隐私

- 每分钟、唤醒及重置时通过 [Codex App Server](https://developers.openai.com/codex/app-server/) 读取 `account/rateLimits/read`。缺失额度留空，数据超过 180 秒或已到重置时间会标记过期。应用不发起模型对话。
- [Codex Hooks](https://developers.openai.com/codex/hooks/) 处理程序只保留事件类型、时间和去重所需的标识摘要。中断不计完成，异常挂起的回合两小时后清除。设备只收到匿名计数和事件，不接收正文、文件名或账户凭据。
- 本地使用显示器通知、显示状态和上次输入距今秒数。无需读取按键内容或更改电源设置。暂停同步会断开蓝牙，Codex 本机统计和额度刷新继续工作。
- 面板等待已认证的工牌回报。工牌上的按键优先。写入期间如遇冲突，以工牌发回的最新值为准。断线或失去有效回报后，设置和电量会隐藏。重新连接不会补发离线期间的操作。

## 排查

| 现象 | 处理 |
| --- | --- |
| 没有纸飞机 | 在 Finder 中打开用户 Applications 下的 Cael Station |
| 未授权 | 在系统设置 → 隐私与安全性 → 蓝牙中允许访问，本机重新签名后可能再次提示 |
| 搜不到工牌 | 在工牌设置 → 蓝牙中确认已开启。已选设备可用「重新连接」，首次使用须先搜索并选择 |
| 提示协议升级 | 确认两端都已升级至 v2，再重新连接以刷新服务。若系统仍缓存旧服务，在 macOS 蓝牙设置中忽略原设备，再在工牌上确认解除配对并按首次流程绑定 |
| 需要换电脑 | 「清除本机选择」只移除本应用保存的选择。工牌只绑定一个主机，换主机须在工牌上解除配对 |
| 额度无法刷新 | 用 `codex login status` 确认登录，检查命令行环境，点击 Codex 旁的刷新 |
| 卸载 | 齿轮菜单内确认卸载，或执行 `./mac/uninstall.sh`。移除应用、登录项、自己的 Hooks 和本地统计，保留其他 Hooks 和系统蓝牙配对 |

## 开发测试

`./mac/test.sh` 用测试数据验证菜单、BLE 回报、断线、冲突、跨日和 Hooks 配置，输出 `mac/.build/station.png` 等离屏截图。仅测试目标链接 C++ 核心。加 `--live` 会只读验证真实账户，打印窗口时长和 Hooks 状态。均不发起配对。

`./mac/bench.sh --once` 返回含本人真实额度的 S2 快照，只应通过管道传给可信的本地程序。下列命令仅输出校验结果。

```bash
./mac/bench.sh --once | awk -F, '$1 == "S2" && NF == 13 { valid=1 } END { print valid ? "PASS" : "FAIL" }'
```
