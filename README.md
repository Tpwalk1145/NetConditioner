# NetConditioner

**NetConditioner（弱网模拟器）** 是一款面向 Windows 10/11 x64 的系统级弱网模拟工具。它通过 [WinDivert](https://github.com/basil00/WinDivert) 在网络层拦截并重新注入 TCP/UDP 数据包，为上行和下行分别施加延时、抖动、带宽限制、随机丢包与连续丢包，用于验证应用在弱网环境下的表现。

项目采用 **C23 + 原生 Win32 API** 编写，发布物是单个 x64 可执行文件：默认使用 LLVM 工具链构建，内嵌 WinDivert 2.2.2 运行时；无需单独安装 WinDivert 或运行库，同时保留 MSVC 回退构建选项。

## 目录

- [核心特性](#核心特性)
- [快速开始](#快速开始)
- [使用指南](#使用指南)
- [参数说明](#参数说明)
- [目标进程过滤](#目标进程过滤)
- [配置文件](#配置文件)
- [停止、恢复与清理](#停止恢复与清理)
- [云更新](#云更新)
- [命令行选项](#命令行选项)
- [故障排查](#故障排查)
- [从源码构建](#从源码构建)
- [架构设计](#架构设计)
- [项目结构](#项目结构)
- [许可证与致谢](#许可证与致谢)

## 核心特性

- **上下行独立控制**：每个配置方案各有六项独立的上行/下行参数，可组合使用，并按 `TCP`、`UDP` 或 `ALL` 过滤。
- **系统级、可限定进程**：在网络层处理非回环 IPv4/IPv6 TCP/UDP 流量；目标进程留空时全局生效，也可按进程名限定最多 64 个程序。
- **多重恢复手段**：全局热键随时启停（默认 `Ctrl + Alt + U`），支持最长运行时间自动停止、额外排队时延上限，以及明确的停止和退出流程。
- **单文件交付**：WinDivert 的 DLL、驱动和许可文本全部作为资源内嵌，首次启用弱网时自动释放到本机运行时目录。
- **原生桌面体验**：托盘图标、隐藏到托盘、实时收发/丢弃/队列统计，以及独立的配置编辑、进程选择和设置窗口。
- **可选的静默云更新**：按 `latest.json` 检查版本，以 HTTPS 下载并校验文件大小与 SHA-256；在弱网停止且界面空闲时静默替换并重启，替换或新版本启动失败会回滚。

## 快速开始

### 系统要求

- Windows 10 / 11 x64。
- 管理员权限：程序清单声明了 `requireAdministrator`，启动时会触发 UAC。

### 使用步骤

1. 从 [Releases](https://github.com/Tpwalk1145/NetConditioner/releases) 下载最新版本，或按[从源码构建](#从源码构建)自行编译。
2. 将 `NetConditioner.exe` 放入任意可写目录并双击运行；需要自动更新时，程序所在目录必须可写。
3. 在“当前配置”中选择方案，或用“新建 / 编辑 / 删除”管理配置方案。每个方案分别设置上行、下行参数与协议后保存。
4. 如需只作用于特定程序，点击“选择进程…”勾选目标进程；不选任何进程时作用于全局。
5. 点击“启动弱网”。运行期间按钮和托盘菜单会变为“停止并恢复”，也可再次按下全局热键切换状态。
6. 关闭主窗口只会隐藏到托盘，弱网仍在运行。使用主界面或托盘菜单的“退出”才会真正结束程序，并在退出前停止弱网。

> **首次使用提醒**：全局模式会影响所有非回环 TCP/UDP 连接，包括远程桌面、下载和系统更新。建议先限定目标进程并设置“最长运行时间”；在远程桌面会话中启动时，程序也会额外弹出风险确认。

> **从旧版本升级**：从 `2.11.0` 升级到当前 C 架构版本时，可直接替换 exe，配置、热键、目标进程与更新清单格式兼容；从早期 `1.x` / `2.0.0` 安装包版升级，请先卸载旧版再使用单文件 exe。升级前建议备份 `config.json`。

### 内嵌运行时的释放位置

首次启用弱网时，程序会从自身资源中释放 `WinDivert.dll` 和 `WinDivert64.sys`，按顺序选择第一个可写目录：

1. `%ProgramFiles%\NetConditioner\runtime\2.2.2\`
2. `%ProgramData%\NetConditioner\runtime\2.2.2\`
3. `%LOCALAPPDATA%\NetConditioner\runtime\2.2.2\`

## 使用指南

### 配置方案与协议

一个配置方案由名称、上行参数、下行参数和协议组成。上行指从本机发出的方向，下行指进入本机的方向；两个方向的参数互不影响。

协议可选 `TCP`、`UDP` 或 `ALL`（见[配置文件](#配置文件)中的 `Tcp` / `Udp` / `All`）。协议过滤对上下行同时生效：不匹配的协议会直接放行。`ALL` 仅表示 TCP 和 UDP，不包含 ICMP、ARP 等其他协议；若要模拟 DNS、QUIC 或 UDP 游戏流量，请选择包含 UDP 的方案。

### 流量范围与统计

- 默认只处理 **非回环** 的 TCP/UDP 流量，支持 IPv4 和 IPv6。`127.0.0.1`、`::1` 等本地回环流量不会被弱网规则影响。
- “发送”是成功重新注入的数据包计数，**包含未经过弱网处理的直通包**，不能直接当作被限速或延时的包数。
- “丢弃”统计被随机丢包、连续丢包或排队上限丢弃的数据包；“队列”是当前方向排队等待发送的包数。
- TCP 下载依赖上行 ACK，因此上行延时、限速或丢包同样可能显著影响下载速度。

### 热键与设置

“设置”中可修改全局快捷键、最长运行时间、最大额外排队时延，以及云更新的开关和地址。快捷键可以只使用单键（如 `F8`），也可配合 `Ctrl / Alt / Shift / Win`；单键会被全局占用，推荐使用组合键。若快捷键注册失败，程序会提示，此时仍可使用界面按钮启停。

## 参数说明

前六项属于配置方案，分别在 `uplink` 和 `downlink` 中独立设置；后两项是全局设置。

| 参数 | 配置字段 | 范围 | 默认值 | 说明 |
| --- | --- | --- | --- | --- |
| 延时 | `delayMs` | 0–60000 ms | 0 | 每个命中数据包的额外等待时间 |
| 延时抖动 | `jitterMs` | 0–60000 ms | 0 | 实际等待时间为 `delayMs + random(0..=jitterMs)` |
| 带宽 | `bandwidthKbps` | 0–1000000 kbps | 0 | 限制该方向平均速率；`0` 表示不限速 |
| 随机丢包 | `randomLossPercent` | 0–100% | 0 | 对每个命中数据包独立按概率丢弃 |
| 连续丢包 - 放行 | `burstAllowMs` | 0–600000 ms | 0 | 周期中的放行阶段时长 |
| 连续丢包 - 丢包 | `burstDropMs` | 0–600000 ms | 0 | 周期中的丢包阶段时长 |
| 最长运行时间 | `maxRunMinutes` | 0–1440 分钟 | 0 | 到时自动停止并恢复网络；`0` 表示不自动停止 |
| 最大额外排队时延 | `maxQueueDelayMs` | 0–60000 ms | 2000 | 限制限速排队带来的额外等待；`0` 表示不限制 |

### 规则与叠加方式

- **抖动**：抖动是叠加在延时上的随机量，取 `0..=jitterMs` 内的整数毫秒；只设置抖动（延时为 0）时，等待时间为 `0..=jitterMs`。
- **丢包判定**：同一方向先判定连续丢包阶段，再按 `randomLossPercent` 独立判定随机丢包。两种规则可与延时、抖动、限速同时启用。
- **连续丢包周期**：
  - 放行和丢包均为 `0`：关闭连续丢包。
  - 仅“丢包”大于 `0`：持续丢包。
  - 仅“放行”大于 `0`：不会丢包。
  - 两者均大于 `0`：从放行阶段开始，按“放行 → 丢包”循环。
- **最大额外排队时延**：它不是总时延上限，只限制限速导致、超出预期发送时间的额外排队。若某个包按当前速率发送会超出该上限，数据包会被丢弃；已入队但超过排队期限的包也会被丢弃。调低可减少卡顿，但更容易丢包。修改后需重新启动弱网才会生效。

## 目标进程过滤

- 目标进程留空时全局生效。可在主界面点击“选择进程…”从当前运行的进程列表中选择，最多 **64** 个；保存的是进程映像名（统一为小写并带 `.exe`，如 `chrome.exe`），同名进程会一起命中。
- 连接与进程的映射来自 Windows 的 TCP/UDP 连接表及进程映像路径。后台线程每 **2 秒** 刷新一次快照；收到未知连接的包时会异步唤醒该线程刷新，数据包处理路径只读快照，不会同步等待系统连接表刷新。
- 新建立的连接在映射刷新完成前会短暂直通；受保护进程、部分系统进程以及无法获得 Owner PID 的流量可能始终无法命中，这是 Windows 权限与连接表可见性的限制。
- 未命中结果有短期负缓存，避免未知流量反复触发刷新；刷新线程随弱网停止立即退出。

## 配置文件

配置保存在 `%APPDATA%\NetConditioner\config.json`，采用 UTF-8、camelCase 字段的 JSON，当前 `version` 为 `1`。以下仅是格式示意，日常使用建议通过界面修改：

```json
{
  "activeProfileId": "office-wifi",
  "version": 1,
  "profiles": [
    {
      "id": "office-wifi",
      "name": "办公网络抖动",
      "protocol": "Tcp",
      "uplink": {
        "delayMs": 80,
        "jitterMs": 20,
        "bandwidthKbps": 5000,
        "randomLossPercent": 1,
        "burstAllowMs": 5000,
        "burstDropMs": 500
      },
      "downlink": {
        "delayMs": 120,
        "jitterMs": 30,
        "bandwidthKbps": 20000,
        "randomLossPercent": 2,
        "burstAllowMs": 5000,
        "burstDropMs": 500
      }
    }
  ],
  "hotkey": { "modifiers": 3, "key": 85 },
  "settings": {
    "maxRunMinutes": 30,
    "maxQueueDelayMs": 2000,
    "processNames": ["chrome.exe"],
    "updateFeedUrl": "",
    "autoUpdate": true,
    "lastUpdateCheckUnix": 0,
    "lastUpdateAttemptUnix": 0,
    "lastAttemptedVersion": ""
  }
}
```

`hotkey.modifiers` 是修饰键位掩码（Alt=1、Ctrl=2、Shift=4、Win=8，默认 `3` 即 Ctrl+Alt），`hotkey.key` 是 Windows 虚拟键码（`85` 即 U）。`last...` 字段是更新服务写入的内部状态，不建议手动修改；推荐通过“设置”更改快捷键和更新选项。

配置文件采用同目录临时文件原子替换，并带跨进程互斥锁。加载时会自动处理异常数据：

- 缺失或为 `null` 的字段回退到默认值；越界的方向参数和全局数值会被裁剪到合法范围；无效的配置方案会被忽略并补齐默认方案。
- 文件不是有效 UTF-8、JSON 损坏或读取失败时，会先把原文件备份到同目录，再恢复默认配置并提示。
- 文件超过 1 MiB 或 `schemaVersion` 不受支持时，使用默认配置但保留原文件并给出提示。
- 保存时会保留未知字段，便于跨版本兼容。

## 停止、恢复与清理

- 点击“停止并恢复”、使用热键切换，或从主界面/托盘退出时，程序会关闭 WinDivert 句柄并停止收发线程；发送线程会尽量重新注入仍在排队的数据包，发送失败或队列清理时丢弃剩余包。强制结束进程或异常退出不会执行正常的停止流程，因此不要把它当作常规停止方式。
- 关闭主窗口或“最小化到托盘”只会隐藏窗口，弱网继续运行；请通过主界面或托盘菜单的“退出”结束程序。
- 停止弱网不会卸载 WinDivert 驱动服务，便于下次快速启动。除 WinDivert 驱动服务外，程序不会安装其他后台服务，也不会修改系统代理设置。退出程序后，可按需手动删除以下程序产生的文件：

```text
%ProgramFiles%\NetConditioner\runtime\
%ProgramData%\NetConditioner\runtime\
%LOCALAPPDATA%\NetConditioner\runtime\
%LOCALAPPDATA%\NetConditioner\update\
%APPDATA%\NetConditioner\              # 保存配置；删除后配置和进程列表会丢失
```

## 云更新

在“设置 → 软件更新”中填写 `latest.json` 地址并保持“自动静默更新”勾选即可启用。复选框默认开启，但更新地址默认为空，**地址为空时不会检查更新**；程序也不预置发布源。

- **地址与传输安全**：只接受 HTTPS；本机回环地址（如 `http://127.0.0.1:...`）允许 HTTP，仅用于调试。重定向逐跳校验：HTTPS 不得降级，非回环来源不得跳转到回环，也不能转向非公网地址；实际请求还会解析目标并拒绝非公网地址。HTTPS 由 WinHTTP/Schannel 使用 Windows 系统证书校验，请只填写可信来源。
- **清单格式**：`build.ps1` 生成 `schemaVersion` 为 `2` 的清单，关键字段为 `version`、`installer.url`、`installer.sha256`、`installer.size`，另含 `publishedAt`、`notes`、`pageUrl`。只有清单版本高于当前版本才会下载。
- **下载与校验**：后台先校验响应大小，再核对清单中的文件大小与 SHA-256，并复核落盘后的临时文件；任何不一致都会拒绝。更新包保存在 `%LOCALAPPDATA%\NetConditioner\update\`。
- **安装时机**：弱网运行中、引擎正在启动/停止或有模态弹窗时不会自动安装，等回到空闲后才会继续。助手会等当前进程退出，再替换原 exe 并启动新版本；替换失败或新版本启动失败时回滚旧版。若程序位于只读目录，替换会失败。
- **检查周期**：界面启动约 5 秒后及此后每 6 小时调度一次更新检查；一次成功检查后 24 小时内不会重复检查，同版本下载失败也会进入约 24 小时冷却。普通检查失败不写入冷却时间，下个周期可重试。

日志位于 `%LOCALAPPDATA%\NetConditioner\update\update.log`（超过 512 KiB 轮转为 `update.log.old`）。联调自更新流程时可设置环境变量 `NC_UPDATE_DRY_RUN=1`，此时会记录日志并跳过实际替换和重启：

```powershell
$env:NC_UPDATE_DRY_RUN = "1"
```

## 命令行选项

以下命令均通过同一个声明了 `requireAdministrator` 的 exe 运行，从资源管理器或普通终端调用时同样会触发 UAC。程序是 GUI 子系统，结果主要写入日志文件而不是标准输出。

| 命令 | 说明 | 输出与退出码 |
| --- | --- | --- |
| `NetConditioner.exe --check-update` | 按当前配置向更新地址检查一次，不下载、不安装 | 日志写入 `%TEMP%\NetConditioner-update-check-<随机id>.log`；发现新版本或已是最新时返回 `0`，未配置地址或检查失败返回 `1` |
| `NetConditioner.exe --licenses` | 导出内嵌的 WinDivert 许可文本并显示提示框 | `%TEMP%\NetConditioner\licenses\WinDivert-LICENSE-<随机id>.txt` |
| `NetConditioner.exe --self-test` | 管理员端到端自测，会临时启停弱网引擎 | 日志写入 `%TEMP%\NetConditioner-selftest.log`；全部通过返回 `0`，否则返回非 `0` |

`--self-test` 覆盖 6 组场景：云更新回环链路（清单解析、下载与 SHA-256 校验、dry-run）、生产过滤器排除回环、上下行延时与发送计数、进程过滤（命中/未命中/下行/IPv6/UDP）、带宽/突发/100% 丢包与恢复、真实网卡方向延时。真实网卡测试会尝试访问 `1.1.1.1:80`，不可达或基线过慢时会跳过，其余测试使用本地回环。单元测试无需管理员权限，见[从源码构建](#从源码构建)。

## 故障排查

| 现象 | 排查方向 |
| --- | --- |
| 找不到 `WinDivert64.sys`（错误 2） | 退出程序后删除报错指向的 `runtime` 目录重试，并检查三个释放位置的写入权限及安全软件隔离记录 |
| 提示“无法准备 WinDivert 运行时” | 检查 `ProgramFiles`、`ProgramData`、`%LOCALAPPDATA%` 对应目录的磁盘空间和写入权限，以及安全软件是否拦截 |
| 拒绝访问（错误 5） | 以管理员身份运行；确认 UAC 未被策略阻止 |
| 错误 577 / 1275 | 检查 Windows 驱动签名策略、安全软件拦截，确认使用的是随程序嵌入的官方 WinDivert 2.2.2 文件 |
| 错误 1058 | 检查 WinDivert 驱动服务状态与安全软件拦截 |
| 提示已有不兼容的 WinDivert 驱动 | 退出其他加载了不同版本 WinDivert 的程序，或重启系统后重试 |
| 全局热键无响应 | 在“设置”中更换未冲突的快捷键；检查是否有其他程序占用同组合键 |
| 目标进程过滤不生效 | 核对进程名是否与任务管理器一致；受保护进程可能无法映射，新连接需等待短暂刷新 |
| 启动弱网后立即恢复或报错 | 查看错误弹窗，运行 `--self-test` 并检查自测日志、Windows 事件查看器和安全软件记录 |
| 云更新不生效或无法替换 exe | 确认已勾选自动更新、填写了有效 HTTPS 地址、同一版本未处于冷却期，且 exe 所在目录可写；检查 `update.log` |
| 更新后未自动重启 | 手动启动程序并检查 `update.log`；也可先运行 `--check-update` 单独验证地址与清单 |
| 构建找不到 `clang-cl` / `lld-link` / `llvm-rc` / `cl` | 按下方依赖安装完整 LLVM 或 VS 2022 Build Tools，并确认工具位于 `PATH`；或改用 `-Toolchain MSVC` |

## 从源码构建

### 环境依赖

- Windows 10 / 11 x64。
- **Visual Studio 2022 Build Tools**：安装“使用 C++ 的桌面开发”工作负载，提供 Windows 头文件与库；与 Windows SDK 一起提供系统库和资源编译器。
- **完整 LLVM/Clang**（默认工具链）：确保 `clang-cl.exe`、`lld-link.exe`、`llvm-rc.exe` 位于 `PATH`，已在 LLVM 23.1.6 验证。
- Windows PowerShell 5.1 或 PowerShell 7。`build.ps1` 支持直接被 PowerShell 调用；`build.cmd` 优先使用 `pwsh`，否则使用 `powershell`。

### 常用命令

```powershell
# 默认 Release：编译 → 单元测试 → 生成单文件 exe 与 latest.json
.\build.ps1

# 只编译并运行单元测试，不生成 dist 发布产物
.\build.ps1 -SkipPackage

# 跳过单元测试
.\build.ps1 -SkipTests

# Debug：输出到 dist\debug\，不生成或更新 latest.json
.\build.ps1 -Configuration Debug -SkipTests

# 回退到 MSVC 的 cl.exe / link.exe / rc.exe
.\build.ps1 -Toolchain MSVC
```

`build.cmd` 可透传上述参数。自动化调用默认不暂停；双击运行时如希望结束后保留窗口，请加 `-Pause`：

```bat
build.cmd -Pause
```

构建行为：

- **增量与并行**：LLVM 模式用 `clang-cl` 生成头文件依赖并增量编译，并行数最多为 `min(CPU 核数, 12)`；MSVC 模式按时间戳串行编译每个翻译单元。编译参数变化会自动触发全量重编。
- **产物校验**：脚本自动定位 VS 2022 环境，最终检查 PE Machine 为 x64；对象文件按源文件相对路径扁平命名，避免不同目录同名源文件互相覆盖。
- **编辑器支持**：自动生成 `build\compile_commands.json`，包含应用源码与测试源码，可供 clangd / VS Code 索引。
- **单元测试**：产物为 `build\tests\NetConditionerTests.exe`，离线运行、无需管理员权限、不修改真实配置。测试只链接 `core` / `config` / `engine` / `update` 的对象文件，不链接 `ui` / `app` / `main.c`，因此这些下层模块若意外引用界面或应用层，会直接链接失败；其余分层约定仍需代码审查保证。

### 构建参数

| 参数 | 说明 |
| --- | --- |
| `-Toolchain <LLVM\|MSVC>` | 选择工具链，默认 `LLVM`；`Clang` 是 `LLVM` 的兼容别名 |
| `-Configuration <Release\|Debug>` | 默认 `Release`；`Debug` 输出到 `dist\debug\`，不生成 `latest.json` |
| `-Version <版本>` | 可选；版本始终取自 `version.txt`，若指定则必须与 `version.txt` 完全一致 |
| `-UpdateBaseUrl <url>` | `latest.json` 中更新包下载地址的前缀，默认 `https://github.com/Tpwalk1145/NetConditioner/releases/latest/download` |
| `-PageUrl <url>` | `latest.json` 中的发布页地址，默认 `https://github.com/Tpwalk1145/NetConditioner/releases` |
| `-Notes <文本>` | `latest.json` 中的更新说明，默认 `版本 <版本>` |
| `-Clean` | 构建前清理 `build` 和 `dist` 目录 |
| `-SkipTests` | 跳过单元测试 |
| `-SkipPackage` | 只编译与测试，不生成 `dist` 发布产物 |
| `-Pause` | 供 `build.cmd` 识别；脚本或直接调用 `build.ps1` 时不自动暂停 |

### 版本管理与发布

1. **同步版本号**：修改根目录 `version.txt`（2–4 段规范整数、每段不超过 Int32、无前导零），并同步 `app.manifest` 的 `assemblyIdentity.version` 为四段形式（例如 `2.12.0` 对应 `2.12.0.0`）。`build.ps1` 会在编译前强校验两者一致。
2. **构建与校验**：在干净工作区运行 `.\build.ps1 -Clean`，不要跳过测试。Release 产物为 `dist\NetConditioner-<版本>-win-x64.exe` 与 `dist\latest.json`；后者记录同一 exe 的 SHA-256 和精确字节数。
3. **精确打标并发布**：为构建对应的完整提交创建注解标签并推送，再把同一份 exe 与 `latest.json` 上传到同一个 GitHub Release。以 `2.12.0` 为例：

   ```powershell
   git rev-parse HEAD
   git tag -a v2.12.0 <完整提交SHA> -m "NetConditioner v2.12.0"
   git push origin v2.12.0
   ```

> **签名提示**：当前构建不对 exe 做 Authenticode 签名，未签名程序可能触发 SmartScreen 提示；`requireAdministrator` 只申请管理员权限，不等于代码签名。如需签名，请在构建后对 exe 签名，并重新计算写入 `latest.json` 的 SHA-256 与大小。已发布的版本标签不要随意移动，否则会影响现有用户的云更新校验。

## 架构设计

### 分层依赖

项目采用严格的单向分层：上层可以依赖下层，下层不得反向依赖上层，层内模块之间也不允许循环引用。核心依赖方向为上层应用组合下层能力：

| 层级 | 目录 | 允许依赖 | 职责边界 |
| --- | --- | --- | --- |
| L0 | `src/core/` | Windows SDK、C 运行库 | 错误、字符串、文件系统、哈希、时钟、JSON、版本、热键、URL、Win32 薄封装；不含业务概念 |
| L1 | `src/config/` | `core` | 配置模型、校验清洗、原子持久化与跨进程锁 |
| L2 | `src/engine/` | `core` + `config` | WinDivert 收发、方向管线、包调度、进程过滤 |
| L2 | `src/update/` | `core` + `config` | 更新清单校验、下载、自更新助手与后台更新服务 |
| L3 | `src/ui/` | `core` + `config` + `engine` | 主窗口、自绘控件、托盘与三个模态弹窗 |
| L4 | `src/app/` | 全部下层 | 组合根、引擎启停编排、命令行命令实现 |
| 入口 | `src/main.c` | `app` + `update` + `core` | 进程入口、命令行分流、提权与单实例守卫 |

`engine` 与 `update` 同层且互不依赖：引擎不感知云更新；更新服务通过 `NcUpdateHost` 回调向上层询问“是否空闲”，并请求保存配置、停止引擎或退出重启。因此更新层可以脱离 GUI 单独测试。

### 线程模型

| 线程 | 位置 | 职责与唤醒方式 |
| --- | --- | --- |
| 主 UI 线程 | `app/app.c` | 唯一的窗口消息循环，所有窗口和控件操作都在此线程 |
| 方向接收线程 | `engine/direction.c` | 每个方向 1 个，阻塞在 `WinDivertRecv`；停止时经 `WinDivertShutdown` 唤醒，完成丢包判定、协议/进程过滤并入队 |
| 方向发送线程 | `engine/direction.c` | 仅在需要延时、抖动或限速时处理队列；用高精度可等待定时器等待，停止经 `stop_event` 唤醒 |
| 进程过滤刷新线程 | `engine/process_filter.c` | 1 个后台线程，`WaitForMultipleObjects` 等待停止事件、按需刷新事件，空闲时 2 秒超时兜底 |
| 引擎启停工作线程 | `app/engine_runner.c` | 按需创建，异步启动/停止引擎，通过 `NcEngineEvents` 把结果 Post 回主线程，并控制最长运行时间 |
| 更新检查工作线程 | `update/service.c` | 按需创建，通过更新事件总线通知主线程；安装状态机在 UI 线程的空闲检查后启动更新助手 |

所有跨线程的“回到 UI”动作统一走 `PostMessageW(NC_WM_APP_EVENTS)`，工作线程不直接调用窗口或控件 API。

### 代码约定

- **字符串**：UTF-8 动态串用 `Str`，UTF-16 动态串与路径用 `WStr`，按需扩容，不依赖固定大小缓冲。
- **路径与文件**：路径拼接用 `nc_path_join_w` / `nc_path_parent_w` / `nc_temp_dir_w`，临时文件用 `nc_create_temp_file_w`，递归删除用 `nc_delete_tree`；避免 `wchar_t name[32768]` 这类 32K 栈缓冲。
- **错误处理**：统一使用 `NcErr` 与 `nc_fail(err, fmt, ...)`，函数返回 `bool`，错误消息是面向用户的中文文本。
- **所有权**：`*_w` 后缀的输出函数把结果写入调用方提供的 `WStr *`（内部先清理再接管），返回 `bool`；`*_take` 转移所有权。

### 新增代码落位

1. 仅涉及字符串、文件、时间、JSON 等通用能力 → `src/core/`；该目录头文件不得包含任何上层头文件。
2. 增删配置字段 → 同步修改 `src/config/config.h`、`config.c` 的读写/清洗/校验逻辑，并在 `tests/test_config.c` 补用例。
3. 影响发包行为 → 优先放到纯算法、易单测的 `src/engine/scheduler.c`；I/O 驱动放 `src/engine/direction.c`。
4. 新增界面弹窗 → 放在 `src/ui/`，接收 `const NcUiHost *`，不得包含 `app/` 头文件。
5. 顶层流程编排（何时、去哪里、调用谁）→ `src/app/`；具体能力（怎么做）留在下层。

## 项目结构

```text
src/
├── core/                 L0 基础原语层（零业务依赖）
│   ├── err.c             统一错误对象 NcErr
│   ├── str.c             UTF-8 Str / UTF-16 WStr、编码转换与字符串列表
│   ├── fs.c              宽路径拼接、递归清理、原子文件读写与临时文件
│   ├── hash.c            FNV-1a 与 Windows CNG SHA-256
│   ├── time.c            单调时钟、时间格式化、PRNG 与唯一 ID
│   ├── json.c            JSON DOM 解析、合并与序列化
│   ├── version.c         版本号解析、规范化与比较
│   ├── hotkey.c          全局热键校验与格式化
│   ├── neturl.c          URL 校验、重定向限制、脱敏与 SHA-256 规范化
│   └── win.c             Win32 薄封装（窗口、GDI、DPI、提权与单实例互斥）
├── config/               L1 配置领域与持久化层
│   ├── config.c          配置模型、进程名规范化、清洗、校验与 JSON 映射
│   └── store.c           配置读写、原子替换、进程间互斥与损坏备份恢复
├── engine/               L2 弱网引擎层
│   ├── flow.c            IPv4/IPv6 + TCP/UDP 五元组解析与哈希
│   ├── scheduler.c       纯算法：突发丢包、带宽整形、最小堆队列与包对象池
│   ├── events.c          引擎事件队列与实时统计快照
│   ├── windivert.c       内嵌运行时释放、动态加载与 WinDivert API 封装
│   ├── process_filter.c  进程枚举、异步连接表刷新与有界负缓存
│   ├── direction.c       单方向收发管线（过滤、丢包、定时等待、队列）
│   └── engine.c          上下行弱网引擎门面
├── update/               L2 云更新与自更新层
│   ├── update_log.c      更新目录 ACL、日志轮转与旧包清理
│   ├── http.c            WinHTTP 请求、超时/大小限制与重定向校验
│   ├── selfupdate.c      自更新助手模式、备份替换与失败回滚
│   ├── update.c          更新清单校验、下载与 SHA-256 复核
│   ├── coordinator.c     24 小时冷却与失败重试策略
│   ├── service.c         后台异步更新服务与空闲安装状态机
│   └── checkupdate.c     --check-update 实现
├── ui/                   L3 原生 Win32 界面层（完全解耦 app）
│   ├── ui_host.c         UI 宿主上下文与公共自绘/配色处理
│   ├── widgets.c         自绘面板/文本/按钮、数值输入与列表控件
│   ├── tray.c            托盘图标、菜单与气泡通知
│   ├── main_window.c     主窗口布局与控件构建
│   ├── profile_editor.c  独立配置方案编辑弹窗
│   ├── process_selector.c 独立目标进程选择弹窗
│   └── settings.c        独立设置弹窗
├── app/                  L4 应用组合与命令层
│   ├── engine_runner.c   引擎异步启停线程与最长运行时间控制
│   ├── app.c             组合根、主窗口消息循环与动作编排
│   ├── licenses.c        --licenses 许可文本导出
│   └── selftest.c        --self-test 端到端验证
└── main.c                入口、命令行分流与管理员/单实例检查

tests/                    离线单元测试（无需管理员权限，不触碰真实配置）
third_party/WinDivert/    内嵌的 WinDivert 2.2.2 二进制、VERSION 与 LICENSE
```

## 许可证与致谢

本程序动态加载并随包分发由 Basil 开发的 [WinDivert](https://github.com/basil00/WinDivert)，其采用 **LGPLv3 或 GPLv2** 双许可。完整许可文本见 [third_party/WinDivert/LICENSE](third_party/WinDivert/LICENSE)，也可运行 `NetConditioner.exe --licenses` 导出查看。感谢 WinDivert 项目及其维护者。
