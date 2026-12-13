# 命令行与便携模式

本文档描述 Browser Tamer 二次开发分支中新增的命令行参数和便携模式行为。

## 命令行

以前只有少量“单词命令”，现在支持标准的选项写法，同时保留旧语法。

```
bt.exe [选项] [url]
```

| 选项 | 说明 |
|---|---|
| `-h`, `--help` | 显示帮助 |
| `-v`, `--version` | 显示版本 |
| `-p`, `--pick` | 强制弹出浏览器选择器 |
| `-b`, `--browser <id[:.]profile>` | 用指定浏览器/配置打开 |
| `-c`, `--config` | 打开配置界面（无参数时也是这个行为） |
| `--register` | 静默注册为系统浏览器（只写 HKCU 注册表，不弹窗） |
| `--list` | 列出浏览器和配置 |
| `--get-default` | 显示默认浏览器 |
| `--set-default <id[:.]profile>` | 设置默认浏览器 |
| `-d`, `--discover` | 重新发现浏览器 |
| `--portable` | 启用便携模式（创建 `.portable` 并重启） |
| `--no-toast` | 本次打开链接不显示提示 |
| `-q`, `--quiet` | 不输出过程信息 |
| `--` | 其后的参数一律当作 URL |

浏览器和配置的 ID 用 `:` 或 `.` 分隔，例如 `chrome:Default`、`chrome.Default`；只写浏览器 ID 时使用它的默认配置。`--browser` 和 `--set-default` 都需要同时给出浏览器 ID。

### 示例

```powershell
# 按规则打开（兼容旧行为）
bt.exe https://example.com

# 强制弹出选择器
bt.exe --pick https://example.com

# 跳过规则，直接指定浏览器
bt.exe --browser chrome:Default https://example.com

# 列出配置、查看/设置默认浏览器
bt.exe --list
bt.exe --get-default
bt.exe --set-default chrome:Default

# URL 以 - 开头时用 -- 结束选项
bt.exe -- --weird-url
```

### 兼容的旧语法

```
bt.exe pick <url>
bt.exe browser list
bt.exe browser get default
bt.exe browser set default <id>.<profile>
bt.exe discover
```

### 注册为系统浏览器

`bt.exe --register` 会把 Browser Tamer 写入当前用户注册表（`HKCU\Software\Clients\StartMenuInternet\` 与 `HKCU\Software\RegisteredApplications\`），
让它出现在 Windows 的「默认应用」候选列表里。整个过程不显示任何窗口；如果进程没有可用的控制台（例如由计划任务或脚本启动），也不会弹出控制台窗口。

需要注意：**Windows 不允许程序静默抢占 http/https 的默认处理程序**。执行 `--register` 只是让 BT 具备候选资格，
最后一步仍需在「设置 → 应用 → 默认应用」里把它选为默认浏览器。命令返回 0 表示注册成功，1 表示失败。

### 退出码

| 退出码 | 含义 |
|---|---|
| 0 | 成功 |
| 1 | 运行失败 |
| 2 | 参数错误 |
| 3 | 找不到浏览器或配置 |

### 控制台与重定向

只有需要输出的命令（帮助、版本、列表、设置默认浏览器等）才会连接控制台；普通的打开链接操作不会创建控制台窗口。

如果标准输出已经被重定向到文件或管道，程序不会把它改回控制台，因此下面的写法可以正常工作：

```powershell
bt.exe --list > browsers.txt
```

所有输出都是 UTF-8。连接到控制台时会把控制台输出代码页切换为 UTF-8，所以中文浏览器名称在控制台和重定向文件里都能正常显示。

## 便携模式

在 `bt.exe` 同目录放一个空的 `.portable` 文件即可启用便携模式，或者执行：

```powershell
bt.exe --portable
```

程序会创建标记文件并自动重启，之后下列数据都保存在 exe 同目录：

- `config.ini`
- `scripts.lua`
- `hit_log.csv`（开启规则命中日志时）
- 用户自定义的图标等相对路径资源

非便携模式下，这些文件位于 `%LOCALAPPDATA%\bt`。

### 注意

- 便携模式下不会再自动创建开始菜单快捷方式。
- 把 BT 注册为系统默认浏览器仍然会写入 `HKEY_CURRENT_USER`，并且记录 exe 的绝对路径；换机器或 U 盘盘符变化后需要重新注册。
- exe 所在目录必须可写，否则 `config.ini` 无法保存。
- 便携模式只影响数据位置，不会自动复制已有的 AppData 配置。
- `bt.exe --portable --help` / `--version` 只打印信息，不会创建标记文件。
- `bt.exe --portable --list > out.txt` 会等待子进程写完，再返回子进程的退出码。
