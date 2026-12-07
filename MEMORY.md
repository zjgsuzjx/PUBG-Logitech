# PUBG-Logitech 项目记忆

新建 Codex 对话后，可以说「先读仓库根目录的 MEMORY.md，再继续」。本文件记录已迁移的改动、验证结果和排查入口。

## 已实现的行为

- 勾选「自动识别」里的 **Enable** 后，程序接收 Windows Raw Input 键盘事件，只在 PUBG 进程 `TslGame.exe` 位于前台时处理这些按键。
- 按 **Tab** 后才截图识别背包。再次按 Tab、按 Esc、切出游戏或背包识别超时都会停止截图。界面的 FPS 只决定截图期间的采样频率。
- 每个枪位连续两张有效画面识别出同一枪名后才更新配件。关包画面误匹配时保留上一组配件，确实拆下配件后可更新为「无」。
- **Ctrl** 切换蹲姿，**Z** 切换趴姿。同一个键再按一次回到站姿。长按只切换一次。启动时默认为站姿，也可以点击「重置为站姿」。
- **1** 和 **2** 切换枪位，使用已从背包读取的枪名和配件。新局拿到枪后先开一次背包。
- G HUB 启动脚本会在配置激活及收到鼠标事件时重试加载生成文件。导出新脚本后，需要在 G HUB 的 PUBG 配置中替换旧脚本并「保存并运行」。

## 代码与运行数据

| 入口 | 职责 |
| --- | --- |
| `pubg/recognizeview.cpp`、`pubg/recognizeview.ui` | 自动识别界面、Raw Input 注册、运行状态和姿态重置 |
| `pubg/recognizer.cpp`、`pubg/recognizer.h` | 前台进程检查、按键状态、背包采样、枪位及配件更新 |
| `pubg/dxgicapture.cpp` | DXGI 单次抓屏，采集不到新画面时让识别线程继续处理状态 |
| `pubg/macro_ghub.lua` | 导出到 G HUB 的启动脚本，负责读取生成文件及分发鼠标事件 |
| `pubg/configc_ghub.lua` | 生成宏参数和运行逻辑的模板 |
| `bin/resource` | 分辨率模板和默认配置。运行时 `resource` 放在 `logi.exe` 同一目录 |

程序生成 `%TEMP%\configc.lua`、`%TEMP%\weapon.lua` 和 `%TEMP%\rec.lua`，分别存放运行配置、武器参数与当前识别结果。识别结果用 `QSaveFile` 整体替换。多个实例共用这些文件，排查时只运行一个版本。个人配置存放在安装目录，不宜作为默认设置提交。

## 排查记录

- 如果三个键盘功能同时失效，先确认 **Enable** 已勾选，再检查底部前台状态以及 `rec.lua` 是否随按键更新。实际测试中，PUBG 以管理员身份运行时，普通权限的键盘版能找到游戏窗口，但没有收到按键。以管理员身份启动键盘版后恢复。
- 如果识别正常但开镜连射无效，先检查 G HUB 的 PUBG 配置脚本是否已加载、是否收到鼠标事件。此前 G HUB 的代理 `lghub_agent.exe` 以普通权限运行时，日志记录了两键按下，但连射循环只运行一次且下拉为零。完全退出 G HUB 后以管理员身份启动，确认代理与 PUBG 权限一致，训练场的 M762 连射恢复。
- `y_sensitive` 在脚本里作除数。此前安装配置出现过 `100`，使下拉量经常被舍入为零。实测恢复值是 `2`。仓库默认值和每台电脑的个人设置分别管理。
- 此前用 G HUB `2023.10.493246` 验证过 `dofile` 读取生成文件。更新 G HUB 后若出现读取报错，应先查看脚本控制台日志。

## 构建与验证

工程入口是 `pubg/pubg.pro`。此前在 Windows x64 用 Qt 5.9.6、MSVC 和 OpenCV 4.5.1 构建。工程文件有上游的绝对 OpenCV 路径，可在独立构建目录使用 qmake 的 `-after` 参数覆盖，避免把本机路径写入仓库。在 x64 Visual Studio Developer PowerShell 中，先设置 `$repo` 为源仓库路径，`$cv` 为 OpenCV SDK 的 `build` 路径。给 qmake 的 OpenCV 路径使用正斜杠。

```powershell
qmake -spec win32-msvc (Join-Path $repo 'pubg\pubg.pro') -after `
  'CONFIG -= debug debug_and_release' 'CONFIG += release' 'TARGET = logi' `
  "INCLUDEPATH += $cv/include" `
  "LIBS = $cv/x64/vc15/lib/opencv_world451.lib kernel32.lib user32.lib gdi32.lib dxgi.lib d3d11.lib dxguid.lib"
nmake /NOLOGO
```

独立运行需要 Qt 运行库、平台插件、对应 OpenCV DLL 和完整的 `resource` 目录。此前通过了 1920×1080 与 2560×1440 的背包模板回归测试，也用 Windows 键盘事件完成过隔离窗口测试。真机曾验证枪位与姿态更新，并在对齐 G HUB 和 PUBG 权限后由用户确认 M762 训练场连射恢复。

迁移到 fork 后重新通过了 Release 构建、启动检查和 2560×1440 配件回归测试。启动检查在隔离临时目录中生成了三个 Lua 文件，并确认初始姿态为站姿。
