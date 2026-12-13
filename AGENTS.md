# WoptiMark 开发约定

## 代码结构

- 本项目使用 C++17、Win32 和 Direct3D 9。保留 GUI 与 CLI 两个入口，命令行参数由 `src/main.cpp` 解析。
- 计分公式放在 `src/core/score.h`，CPU 和硬盘负载放在 `src/benchmarks/`，显卡负载放在 `src/graphics/`。界面在 `src/ui/`，通过 `src/core/events.h` 接收进度和成绩。
- 参考机数据放在 `data/`。程序相对于可执行文件定位 `data/reference.csv`。保留原始数值和顺序，已知的历史偏差见 README。
- 源码使用 UTF-8，按 `src/.clang-format` 排版。新增编译单元时同步更新 `build.cmd` 的编译和链接列表。不要对 `third_party/` 批量格式化。

## 构建与验证

- 在项目根目录用 PowerShell 执行 `.\build.cmd`。使用 MSVC x86 工具链，CPU 测试依赖 32 位内联汇编和 x87。
- 改动后执行 `.\WoptiMark-cli.exe test`。改动计分时保留原有计时、取整和封顶顺序，并为边界情况补充测试。
- 界面或渲染改动可在 `obj/` 下运行 `..\WoptiMark-cli.exe reference-test`、`..\WoptiMark-cli.exe graphics-test` 或 `..\WoptiMark-cli.exe gui-test`。诊断位图写入当前目录。前台图形测试优先用 `display --pattern` 避免显示私人桌面。
- 发布前执行 `.\scripts\package.ps1`，解压 `dist/WoptiMark.zip`，从其他工作目录调用其中的 CLI 自检，确认数据和许可文件齐全。

## 本地材料与提交

- 分析原版时优先静态检查。如确需启动原版 WoptiUtilities.exe，仅允许在 Sandboxie 的 Temp 沙盒中运行。此限制针对原程序。
- 不提交个人录屏、桌面截图、Ghidra 工程、内存映像或构建产物。提交前检查 `git diff --cached --stat` 和 `git diff --cached --check`。
- 使用简短的 Conventional Commits 标题，例如 `fix: 修正硬盘分数显示`。项目原创代码采用 GPL-2.0-only，保留第三方许可。
