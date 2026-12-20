# NoteX — 游戏记事本（Guild Wars 2 · Nexus Addon）

一个 Nexus 插件（x64 DLL）：在《激战2》里随时呼出一块记事本，界面仿照「游戏记事本」：保存 / 设置 / 发公屏、频道选择、字体/字号/颜色/透明度可调，**选中文本只发选中部分**。

![screenshot](screenshot.png)

## 功能

| 功能 | 说明 |
|---|---|
| 悬浮记事本 | 多行文本编辑，可拖动 / 拉伸窗口，位置大小自动记住 |
| 自动保存 | 停止输入 1.5 秒后写入 `addons/NoteX/notes.txt`（UTF-8）；「保存」立即存盘并另存一份带时间戳的备份到 `addons/NoteX/backup/notes_YYYYMMDD_HHMMSS.txt` |
| 发公屏 | 点一下自动发送：切回游戏窗口 → 回车开聊天框 → Ctrl+V 粘贴「频道前缀 + 内容」→ 回车发送 |
| 频道选择 | 下拉框（中文客户端）：`/公会`、`/公会1`…`/公会6`、`/说`、`/地图`、`/队伍`、`/团队`、`/战队`、`/私聊` |
| 选择性发送 | 在正文里**选中若干行**再点「发公屏」→ 只发选中的内容（换行会变成空格）；不选则发全部 |
| 字体 / 字号 / 颜色 | 字体下拉 + 字号 9~48 + 取色器：**只作用于选中的文字**（RichEdit 富文本；格式仅在本次会话保留，重开会回到默认浅灰白） |
| 颜色 | 「颜色」按钮弹出系统取色器 → **选中文字的颜色** |
| 透明度 | 「透明」20~100，整窗半透明 |
| 置顶 | 复选框，始终在最前 |
| 定时提醒 | 勾「提醒」+ 分钟数 + 提醒文字 → 到点：屏幕中央**大号黄字提示(8秒, 字号可调)** + **SAPI 语音朗读** + 提示音 |
| 提醒字号 | 「提醒字号」输入框 20~300（默认 96 像素） |
| 语音设置 | 语音开关、音量 0~100(默认55)、语速 -10~10、音色下拉（运行时枚举本机 SAPI 音色；「系统默认」会自动选中文音色） |
| 右键菜单 | 正文支持右键：剪切 / 复制 / 粘贴 / 全选 / 清空 |
| 设置折叠 | 「设置」按钮收起/展开字体、字号、颜色、透明等设置行 |
| 显隐热键 | Nexus 快捷键，标识 `NOTEX_TOGGLE`（默认 ALT+N，可在 Nexus 快捷键页改） |
| 设置持久化 | `addons/NoteX/settings.txt`（UTF-8） |

## 安装

1. 把 `NoteX.dll` 放到 `Guild Wars 2/addons/NoteX.dll`（**addons 根目录**，不是子文件夹）
2. 游戏内 `Ctrl+O` → **Addons** → 找到 **NoteX** → 点 **Load**（新插件默认禁用）
3. 按 `NOTEX_TOGGLE` 热键呼出/隐藏

## 使用要点

- 发公屏：先在「频道」下拉里选频道（如 `/地图`），再点 **发公屏**（自动粘贴并发送）。
- 只想发其中一条/几条：在正文里把那几行**选中**，再点 **发公屏**。
- 「设置」可把设置行收起来，界面更简洁。

## 编译

源码：`NoteX.c`（C，Win32，只依赖 `Nexus.h`）

- **MinGW-w64**：`x86_64-w64-mingw32-gcc -shared -O2 -o NoteX.dll NoteX.c -I. -luser32 -lgdi32 -lcomdlg32`
- **MSVC**：`cl /nologo /LD /O2 NoteX.c /I. /link user32.lib gdi32.lib comdlg32.lib /OUT:NoteX.dll`
- 随包 `NoteX.dll` 用 TCC 0.9.27 编译（x64，~24 KB）

`Nexus.h` 来自 [RaidcoreGG/RCGG-lib-nexus-api](https://github.com/RaidcoreGG/RCGG-lib-nexus-api)（MIT），API 版本 `NEXUS_API_VERSION 6`。

## 发布到 Nexus 插件平台（raidcore.gg）

1. 推到 GitHub 仓库并创建 Release，附上 `NoteX.dll`
2. 在 `NoteX.c` 的 `GetAddonDef()` 里把 `Provider = UP_GitHub`、`UpdateLink = "https://github.com/<you>/NoteX"` 后重编
3. 在 raidcore.gg 建项目并登记本插件 Signature `0x4E6F7445`，提交审核

## License

MIT（见 `LICENSE`）
