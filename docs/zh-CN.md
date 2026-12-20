# MIDI++ 简体中文版维护指南

`zh_cn` 跟踪 Zephkek/MIDIPlusPlus 的源码，并单独维护中文资源和构建流程。版本号、作者和授权沿用上游，见 [GPL-3.0](../LICENSE) 和 [版本资源](../MIDI++/MIDI++.rc)。使用 WinMM 或 KSMidi 的方式不变。

## 构建与运行

在 Windows 10 或 11 安装 Visual Studio 2022 的“使用 C++ 的桌面开发”工作负载及 Windows SDK。打开 `MIDI++.sln`，选择 **Release / x64** 构建。也可以在 x64 Native Tools Command Prompt 的仓库根目录运行以下命令。

```bat
msbuild "MIDI++.sln" /t:Restore /p:Configuration=Release /p:Platform=x64
msbuild "MIDI++.sln" /m /p:Configuration=Release /p:Platform=x64
```

项目使用 v143、C++20、Unicode、`/utf-8` 和静态 C++ 运行库。使用 VS 2026 的 v145 工具集时，可按上游说明传入 `/p:PlatformToolset=v145`。构建后从 `x64/Release` 启动程序，或将下列文件一起解压到可写目录。

```text
MIDI++.exe
Localization/zh-CN.json
config.json
LICENSE
```

图标、启动图和版本信息由资源脚本嵌入 EXE。程序首次运行会创建 `midi` 文件夹。MSBuild 只在缺少 `config.json` 时复制默认配置，保留运行时保存的设置。升级已有安装时也请保留自己的配置文件。

### 检查与打包

Python 3 仅用于测试和打包，运行 MIDI++ 无需 Python。只检查词表可在任意平台执行第一行。其余命令从 x64 Native Tools Command Prompt 执行。

```bat
python tests/check_localization.py
cl /nologo /std:c++20 /utf-8 /EHsc /MT /DNOMINMAX /DUNICODE /D_UNICODE /Fe:x64\LocalizationTests.exe /Fo:x64\ tests\LocalizationTests.cpp MIDI++\Localization\Localization.cpp MIDI++\ConfigHandler.cpp MIDI++\Input.cpp MIDI++\Song.cpp user32.lib gdi32.lib
python tests/check_localization.py x64/LocalizationTests.exe
python scripts/package_zh_cn.py x64/Release x64/MIDI++-zh-CN-Release-x64.zip
```

测试程序由 Python 在临时目录内分进程启动。它测试完整、缺失、损坏、根节点错误和非法 UTF-8 词表，检查不安全的格式串、并发读取、配置往返和双音轨 MIDI 样例。按键输出和真实设备需要另行实测。

[工作流](../.github/workflows/build.yml) 保留 Jeinse/main 的手动构建、MSBuild 还原和 Release x64 编译。向 `zh_cn` 推送或提交以该分支为目标的 PR 时也会运行。构建机固定为 `windows-2022`，使用仓库相对路径。打包脚本核对 x64 PE、运行目录中的语言文件和许可证，始终装入仓库默认配置，排除用户曲库、设备偏好和调试文件。上传的单个 ZIP 为 `MIDI++-zh-CN-Release-x64.zip`，工作流没有创建标签或发布 Release 的步骤。手动运行时需要在 Actions 中选择 `zh_cn`，GitHub 还要求默认分支已有同路径的手动工作流。

## 翻译如何生效

- [本地化模块](../MIDI++/Localization/Localization.cpp) 在主窗口和启动画面创建前初始化。它从 EXE 所在目录加载 [zh-CN.json](../MIDI++/Localization/zh-CN.json)，复用项目的 nlohmann/json 和 Win32 UTF-8 转换。只读缓存同时保存 UTF-8 和 UTF-16 文本，进程运行期间不重载。绘制时只做内存查找，实时 MIDI 回调不查词表。
- `loc::tr` 接受英文 `const char*` 或 `const wchar_t*`。命中时返回缓存内的指针，未命中时直接返回输入指针。保存指针时请使用字符串字面量或确保输入在使用期间有效。局部临时字符串要在同一表达式中复制结果。
- 仅翻译程序提供的界面文字。主窗口的 `control`、`panel` 和 `say`、拟人化窗口的 `make`、力度编辑器的 `CreateButton` 已统一处理。对文字更新、菜单、消息框和自绘标签，在交给 Win32 或 GDI+ 前查表。设备列表和自定义曲线按索引操作，不对用户输入查表。鼓轨检测只看原始音轨元数据，检测后才给无名音轨生成本地化名称。GM 乐器名和调名只在展示时翻译。
- 找不到文件或 JSON 解析失败时，程序沿用英文。个别空译文、非字符串、嵌入空字符或格式占位符不匹配时，仅该条回退。要临时使用英文，可退出程序，把运行目录的 `zh-CN.json` 改名后重新启动。

## 添加和更新译文

1. 编辑 UTF-8 JSON 对象。英文键需匹配编译后的原文，保留大小写、前后空格、换行和转义。相邻的 C++ 字面量需要合成一个键。普通按钮如 `"Play": "播放"`。主面板使用 `"Log": "日志"`，力度曲线按钮使用 `"curve.Log": "对数"`，查不到时两处均回退为 `Log`。
2. 动态信息用 `loc::format` 或已有的 `say`。先翻译模板，再填入文件名、音轨名、数值等参数。保持每个占位符的类型、精度、正负号及顺序完全一致，包括 `%%`。窄字符串用 `%s`，宽字符串用 `%ls`。增加格式类型时同时检查模块的 `sameFormats` 和 Python 校验规则，添加测试。不要把外部数据用作格式串。
3. 保持配置键名、枚举、窗口类名、目录和协议不变。不要翻译曲目名、已保存的预设名、设备名、目标窗口名和按键标识。新功能如依靠文本比较做判断，保留其内部英文值，单独翻译显示标签。
4. 运行检查后复制词表至 EXE 旁的 `Localization` 文件夹并重启。修改词表本身无需重新编译。若 Visual Studio 判断项目已是最新状态，可直接复制词表或运行上述 MSBuild 命令。

## 同步上游

先在干净的 `zh_cn` 工作树建立临时同步分支，核对已有 `upstream` 指向 Zephkek/MIDIPlusPlus。仅在没有该远端时添加它。

```sh
git switch zh_cn
git remote -v
git remote add upstream https://github.com/Zephkek/MIDIPlusPlus.git
git fetch upstream main
git switch -c sync/upstream-zh-cn
git diff HEAD...upstream/main -- "MIDI++" ".github/workflows"
git merge upstream/main
```

解决冲突时优先保留上游业务逻辑，再核对文本入口、项目编译项、资源复制和 CI。Jeinse/main 与上游的项目文件可能不同步，构建脚本应单独比较。用 `python tests/check_localization.py` 检查常见调用点、重复键及占位符。该检查只做静态扫描，仍须人工检查条件表达式、数组、动态拼接、`AppendMenuW`、`SetDlgItemTextW`、`CB_ADDSTRING`、`MessageBoxW`、`DrawTextW` 和 `DrawString`。补齐新键，确认旧键无引用后再删除。通过构建和运行检查后合回 `zh_cn`。

## 显示和已知边界

- 应用绘制文字优先使用 Microsoft YaHei UI，依次尝试 Microsoft YaHei、Noto Sans CJK SC 和 SimSun，最终回退至原字体。系统标题栏、原生菜单和消息框按钮由 Windows 负责字体和语言选择。系统缺少中文字形时需要安装简体中文字体。不会更改系统字体设置。
- 保留 MIDI、BPM、MidiConnect、Midi2Key、M/S（静音/独奏）、力度记号及快捷键。WinMM、KSMidi、驱动和系统返回的诊断详情可能为英文。旧 MIDI 文件的非 UTF-8 元数据仍按上游方式使用系统代码页回退。超长用户文本仍可能显示省略号。
- 建议在 100%、125%、150%、200% 和混合 DPI 屏幕上检查深浅主题、完整和紧凑模式、液晶屏、长窗口名、菜单、曲线悬停提示、鼓轨和实时通道。用真实键盘测试 MIDI 输入、MidiConnect、目标窗口切换、延音、紧急停止及高密度曲目。模拟环境的结果不能代表 Windows 驱动或游戏端时延。
