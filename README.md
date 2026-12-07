# 614-project

Cocos2d-x 4.0 限时餐厅课程项目。当前是工程骨架，运行后显示 **Kitchen Prototype**。公共头文件和三人联调说明已经放入项目。

## Windows 构建

安装 Visual Studio 2026 的「使用 C++ 的桌面开发」工作负载，包含 Windows SDK 和 C++ CMake 工具。使用 **Win32（x86）** 目标与 SDK 的预编译依赖对应。

准备完整的 Cocos2d-x 4.0 SDK。本机已准备在 `D:\Cocos2d-x\cocos2d-x-cocos2d-x-4.0`。队友可使用自己的 SDK 路径。同一目录下应有 `cocos/CMakeLists.txt` 和 `external/CMakeLists.txt`。如果从 GitHub 获取，请使用 [4.0 源码包](https://codeload.github.com/cocos2d/cocos2d-x/zip/refs/tags/cocos2d-x-4.0) 和 [匹配的 metal-support-22 依赖包](https://codeload.github.com/cocos2d/cocos2d-x-3rd-party-libs-bin/zip/metal-support-22)。解压源码后，将依赖包最外层目录内的内容解压到 SDK 的 `external/` 下。

在团队仓库根目录打开 PowerShell。将第一行换成自己电脑上的 SDK 路径。

```powershell
$sdk = 'D:\Cocos2d-x\cocos2d-x-cocos2d-x-4.0'
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$cmake = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'

& $cmake -S . -B build -G 'Visual Studio 18 2026' -A Win32 '-DCMAKE_POLICY_VERSION_MINIMUM=3.5' "-DCOCOS2DX_ROOT_PATH=$sdk"
& $cmake --build build --config Debug --target Kitchen614
```

打开 `build/Kitchen614.slnx`，选择 **Debug | Win32**，按 **F5**。也可以直接运行 `build/bin/Kitchen614/Debug/Kitchen614.exe`，它的 DLL 和 `Resources/` 与程序放在一起。

## 三人开工入口

| 负责人 | 文件 | 本轮任务 |
|---|---|---|
| A | `Classes/Kitchen/` | 从 `KitchenWorld` 接入，按 `Player`、`Station` 文件中的注释实现玩家和工位 |
| B | `Classes/Common/KitchenTypes.h`、`Classes/Session/GameSession.h` | 维护共用数据，接通菜谱、订单和整局规则 |
| C | `Classes/Scenes/`、`Classes/Input/`、`Classes/UI/` | 按骨架注释开发场景、键盘输入和 HUD，先用假快照验证画面 |

具体字段、方法和首轮番茄汤验收流程见 [ABC 联调接口约定](docs/interface-contract.md)。
每人分工和各模块的检查办法见 [文件归属与验收清单](docs/file-ownership.md)。

新增 .cpp 文件时，将它加入 `CMakeLists.txt` 的 `GAME_SOURCE` 列表。生成文件在 `build/` 下，该目录已被 Git 忽略。
