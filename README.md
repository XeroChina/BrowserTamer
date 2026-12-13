# Browser Tamer（中文汉化版 · 二次开发自用）

> 本仓库是基于 [aloneguid/bt](https://github.com/aloneguid/bt)（Browser Tamer）的**二次开发版本，仅供个人自用**。
> 在原项目基础上做了**界面中文化**并修复了若干本地构建 / 显示问题。
>
> 所有核心功能与设计均来自原作者。**如果这个工具对你有用，请优先支持原作者。** 🙏

## 这是什么

Browser Tamer 是一个 Windows 上的"浏览器调度器"：把它设为系统默认浏览器后，你点开的每个链接都会先经过它，按你设定的**规则**自动用指定的浏览器 / 配置文件打开——例如某个论坛固定用 Chrome 的某个账号、公司网站固定用 Edge。没有匹配规则时，可以弹出选择器让你手动挑，或直接交给默认浏览器。

它平时**不需要常驻**：点链接时由 Windows 临时拉起，判断完立即退出。

## 本版本相对原版的改动

- 界面全面中文化（主配置窗口、选择器、通知气泡、规则区等）
- 加载微软雅黑并合并 CJK 字形，修复中文显示为方块 / 问号的问题（普通字体与等宽字体均已处理）
- 修复 `grey` 子模块在 Windows 下 `unistd.h` 无条件包含导致的编译失败
- 构建流程（GitHub Actions）针对本 fork 做了调整：关闭 push 自动构建，改为手动触发；发布相关配置改用仓库自带 token
- 新增完整的命令行参数（`--help` / `--version` / `--pick` / `--browser` / `--list` / `--get-default` / `--set-default` / `--discover` / `--portable` / `--no-toast` / `--quiet`），并兼容旧的单词命令
- 新增便携模式：在 exe 同目录放置 `.portable`（或执行 `bt.exe --portable`），配置、脚本、日志全部跟随 exe

> 说明：这些改动仅为满足个人使用，**未经过全面测试**，不保证适用于所有环境。已知仍有未根治的问题（例如批量隐藏浏览器时的保存行为），个人使用规则功能已足够，故暂未处理。

## 命令行与便携模式

详见 [docs/cli-and-portable.md](docs/cli-and-portable.md)。快速示例：

```powershell
bt.exe --list                 # 列出浏览器和配置
bt.exe --get-default          # 显示默认浏览器
bt.exe --set-default chrome:Default
bt.exe --pick https://example.com
bt.exe --browser chrome:Default https://example.com
bt.exe --portable             # 启用便携模式（数据跟随 exe）
bt.exe --register             # 静默注册为系统浏览器（需在设置里最终确认）
```

## 请支持原作者

- 原项目主页与文档：<https://www.aloneguid.uk/projects/bt/>
- 原项目仓库：<https://github.com/aloneguid/bt>
- 请作者喝杯咖啡：<https://www.buymeacoffee.com/alonecoffee>

## 许可

沿用原项目许可，详见 [LICENSE](LICENSE)。原作者版权归其所有。
