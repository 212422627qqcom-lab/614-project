# 限时餐厅 · Kitchen 614

**[下载 Windows 游戏 v1.0.1](https://github.com/212422627qqcom-lab/614-project/releases/download/v1.0.1/Kitchen614-Windows-x86.zip)** · [项目报告 PDF](https://github.com/212422627qqcom-lab/614-project/releases/download/v1.0.1/Kitchen614-Report.pdf) · [发布页](https://github.com/212422627qqcom-lab/614-project/releases/tag/v1.0.1)

《程序设计范式》三人课程项目。使用 C++ 与 Cocos2d-x 4.0 开发的单人厨房游戏。玩家在两张地图上取料、加工、装盘和交付，倒计时结束时达到目标分即可过关。

[项目报告](docs/project-report.md) · [B 的 AI 代码问答（64 组，ZIP）](docs/B-AI-records.zip) · [第三方库与素材](docs/third-party.md) · [测试代码](tests/) · [提交记录](https://github.com/212422627qqcom-lab/614-project/commits/main/)

## 启动与操作

拿到 Windows 成品包后，先完整解压，进入 `Kitchen614` 文件夹双击 `Kitchen614.exe`。保留同目录下的 DLL 和 `Resources`。当前窗口标题为 `Kitchen Prototype`。源码包需按下文编译。

| 按键 | 操作 |
|---|---|
| WASD 或方向键 | 移动或转向。朝工位方向按一次，即可面向它 |
| E | 取放物品、装盘、交付或丢弃 |
| 空格 | 面向切菜台按三次完成切配 |
| Esc | 暂停或继续。暂停菜单还可重开或返回选关 |

**第一次玩建议选第一关。** 从盘架取盘，放在装盘台。取番茄放到切菜台，切三次后取出，放入炉子。满 5 秒取出，满 8 秒就会烧焦。将熟番茄放进盘里，再拿起整盘到出餐口交付，得 40 分。等烤土豆订单出现，再做一盘烤土豆即可达到 60 分目标。计时结束后显示结果。

## 菜谱与关卡

| 菜品 | 每盘配方，各一份 | 分数 |
|---|---|---:|
| 番茄汤 | 切好再加热的番茄 | 40 |
| 田园沙拉 | 切好的番茄、切好的生菜 | 20 |
| 烤土豆 | 生土豆直接加热 | 30 |
| 牛排 | 生牛肉直接加热 | 45 |
| 番茄土豆牛腩 | 番茄切好再加热，土豆、牛肉分别直接加热，三份熟食装入同一盘 | 80 |

| 关卡 | 时限 | 目标 | 发单顺序 |
|---|---:|---:|---|
| 标准厨房 | 180 秒 | 60 分 | 番茄汤、烤土豆、田园沙拉、番茄汤、烤土豆 |
| 分隔厨房 | 150 秒 | 75 分 | 烤土豆、牛排、番茄土豆牛腩、田园沙拉、烤土豆 |

每次只能手持一件物品。装盘顺序不限，数量和加工状态必须完全匹配。同时最多三张订单，同菜优先完成最早发出的有效订单。到达截止时刻即失效。交错菜不会收盘或加分，可在垃圾桶丢弃。暂停会冻结关卡、订单和炉子。

## 从源码构建

本机验证环境为 Windows、Visual Studio 2026 Community、MSVC x86 工具链、Windows SDK、CMake 4.3 和 Cocos2d-x 4.0。安装 Visual Studio 的“使用 C++ 的桌面开发”工作负载及 CMake 工具。预编译依赖使用 Win32（x86）。

1. 准备 [Cocos2d-x 4.0 源码](https://codeload.github.com/cocos2d/cocos2d-x/zip/refs/tags/cocos2d-x-4.0) 和 [metal-support-22 外部依赖](https://codeload.github.com/cocos2d/cocos2d-x-3rd-party-libs-bin/zip/metal-support-22)。将依赖包顶层目录内的内容放进 SDK 的 `external`。确保 SDK 下有 `cocos/CMakeLists.txt` 和 `external/CMakeLists.txt`。SDK 独立于本仓库。
2. 在仓库根目录启动 PowerShell，按实际安装位置修改第一行。首次构建需编译引擎。

```powershell
$sdk = 'D:\Cocos2d-x\cocos2d-x-cocos2d-x-4.0'
$vswhere = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$cmake = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
& $cmake -S . -B build -G 'Visual Studio 18 2026' -A Win32 '-DCMAKE_POLICY_VERSION_MINIMUM=3.5' "-DCOCOS2DX_ROOT_PATH=$sdk"
& $cmake --build build --config Release --target Kitchen614
& .\build\bin\Kitchen614\Release\Kitchen614.exe
```

若有其他电脑生成的 CMake 缓存，可改用新的构建目录并同步修改启动路径。缺少 DLL 时先确认已完整解压，再核对 [Microsoft x86 运行库](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist)。

## 测试

### B 的规则测试（四组，17 个用例）

先在上面的 PowerShell 会话中设置 `$cmake`。若已配置主工程，在项目根目录执行以下命令。测试通过公开接口调用生产代码，无需启动游戏窗口。

```powershell
$ctest = Join-Path (Split-Path $cmake) 'ctest.exe'
& $cmake --build build --config Release --target RuleTests
& $ctest --test-dir build -C Release -L rules -V
```

没有安装 Cocos2d-x SDK 时，保留 Visual Studio 的 C++ 工具链和 CMake 即可。在根目录单独配置 tests，使用不同的构建目录。

```powershell
$ctest = Join-Path (Split-Path $cmake) 'ctest.exe'
& $cmake -S tests -B build/rules -G 'Visual Studio 18 2026' -A Win32
& $cmake --build build/rules --config Release --target RuleTests
& $ctest --test-dir build/rules -C Release -L rules -V
```

| 测试程序 | 用例数 | 验证内容 |
|---|---:|---|
| [RecipeBookTest](tests/RecipeBookTest.cpp) | 4 | 五道菜的得分与配方、换序、重复数量、错误状态 |
| [LevelLoaderTest](tests/LevelLoaderTest.cpp) | 3 | 出生点、时限、发单计划、无效编号 |
| [OrderManagerTest](tests/OrderManagerTest.cpp) | 5 | 同菜优先级、超时边界、满单跳过、跨帧与重置 |
| [GameSessionTest](tests/GameSessionTest.cpp) | 5 | 真实厨房交互、暂停、交付失败保盘、达标与重开 |

前三组是单元测试，最后一组是整局集成测试。CTest 汇总的是 4 个程序，详细输出中的每条 [PASS] 对应一个用例。失败时查看 [FAIL]、文件行号和条件。只演示订单逻辑时，可在最后一条命令后追加 `-R OrderManagerTest`。

日常回归测试时，可把 CTest 命令中的 `-V` 换成 `--output-on-failure`，只在测试失败时显示对应程序的详细输出。

### 输入与厨房测试

输入测试在上述 PowerShell 会话执行。厨房测试在 VS 的 **x86 Native Tools Command Prompt** 中从仓库根目录执行。

```powershell
& $cmake --build build --config Release --target InputControllerTest
& .\build\Release\InputControllerTest.exe
```

```bat
if not exist build mkdir build
cl /nologo /EHsc /utf-8 /IClasses tests\test_kitchen.cpp Classes\Kitchen\KitchenWorld.cpp Classes\Kitchen\Player.cpp Classes\Kitchen\Station.cpp /Fo:build\ /Fe:build\KitchenTest.exe
build\KitchenTest.exe
```

## 分工与代码入口

| 成员 | 主要目录 | 职责 |
|---|---|---|
| A · xuaton | [Kitchen](Classes/Kitchen/) | 移动、碰撞、手持物、工位行为、加工计时 |
| B · lucas | [Common](Classes/Common/) 和 [Session](Classes/Session/) | 公共类型、关卡、配方、订单、出餐计分、状态管理 |
| C · qianfanhuo666 | [Scenes](Classes/Scenes/)、[Input](Classes/Input/)、[UI](Classes/UI/) | 菜单、键盘、绘制、订单卡与反馈 |

`proj.win32` 提供 Windows 入口，`Classes/AppDelegate.cpp` 创建主菜单。`docs` 下早期接口和更新清单保留开发过程，当前玩法以项目报告和实际关卡配置为准。AI 使用范围见报告，问答材料在公开仓库外单独整理。
