# 限时餐厅｜第三方组件与素材来源

核对范围为 `4eed0b1` 对应的 Windows 工程、SDK 文件及本地运行包。构建依赖、模板文件和实际加载的资源分开列示。项目组的玩法实现位于 `Classes`，SDK 及 external 源码放在仓库外。

## 玩法和工程来源

- 选题来自《2026 年〈程序设计范式〉期末项目说明》第 2–3 页“选题二 限时餐厅”。《胡闹厨房》和 Cooked Over 为课程列出的玩法参考。本项目使用按格移动、限时订单和工位加工。资源目录中未发现来自上述游戏的角色、地图或音乐文件。
- Windows 入口、引擎启动框架、HelloWorld 示例和 CMake 脚手架沿用 [Cocos2d-x 4.0 C++ 模板](https://github.com/cocos2d/cocos2d-x/tree/cocos2d-x-4.0/templates/cpp-template-default) 并做了项目适配。引擎许可见 [MIT 原文](../LICENSE-cocos2d-x.txt)。模板及示例文件保留各自的版权声明。
- 外部依赖来自 [Cocos2d-x 第三方依赖包](https://github.com/cocos2d/cocos2d-x-3rd-party-libs-bin/tree/metal-support-22)。版本标识采用构建说明指定的 SDK 标签和依赖包标签。下表按组件分别列出依据。

## 运行与构建组件

| 来源 | 用途 | 许可或核查依据 |
|---|---|---|
| [Cocos2d-x 4.0](https://github.com/cocos2d/cocos2d-x/tree/cocos2d-x-4.0) | 场景、节点、绘制、事件、计时 | 引擎主体 MIT，第三方部分各自授权 |
| [GLEW](https://glew.sourceforge.net/credits.html) | glew32.dll 提供 OpenGL 扩展入口 | SDK 的 glew.h 包含 BSD 风格声明及 Mesa、Khronos 相关声明 |
| [GLFW](https://www.glfw.org/license.html) | Win32 窗口与输入支持 | zlib/libpng 风格许可，SDK 头文件标注 3.3 |
| [zlib](https://zlib.net/zlib_license.html) | zlib1.dll 提供压缩和解压支持 | zlib 许可，Win32 头文件标注 1.2.5，不据此推断 DLL 的精确版本 |
| [Microsoft Visual C++](https://learn.microsoft.com/cpp/windows/redistributing-visual-cpp-files) | Win32 成品中的 MSVCP、VCRUNTIME、CONCRT 等运行库 | Visual Studio 随附的可再发行组件，遵循对应版本微软许可。使用 x86 Redist 目录中的发行版文件 |
| Windows 系统组件 | OpenGL、系统窗口、输入和 Microsoft YaHei 字体 | 按系统许可使用。系统字体由 createWithSystemFont 调用，无需复制微软雅黑字体文件 |

[随附声明](third-party-notices.txt) 从 SDK 的 licenses 目录及 Win32 的 GLEW、GLFW、zlib 头文件提取，保留原文。交付运行包时应一并携带适用的许可声明。

### 引擎间接依赖

本机生成的 `build/Kitchen614.vcxproj` 中，AdditionalDependencies 还列出了下列候选链接库。链接列表不能证明所有组件都被打入成品，也不代表游戏启用了全部功能。

| 类别 | 工程列出的组件 | 来源和核查方式 |
|---|---|---|
| 图像、字体和文本 | libjpeg、libpng、WebP、FreeType、iconv、ConvertUTF | SDK external 对应目录。JPEG、PNG 和 Unicode 声明见随附文件 |
| 碰撞、路径和几何 | Box2D、Chipmunk、Bullet、Recast、Clipper、Poly2Tri、edtaa3func | 由引擎构建引入。玩家碰撞使用项目自身的网格判断。Box2D、Chipmunk、Poly2Tri、AA-EDT 声明见附录 |
| 网络和音频 | curl、libwebsockets、OpenSSL、libuv、mpg123、Ogg、Vorbis、OpenAL | 本项目未将联网或音频作为玩法。curl、libwebsockets 和 Ogg/Vorbis 声明见附录 |
| 数据处理 | tinyxml2、xxHash、XXTEA、MD5、unzip | SDK external 下各组件的源码头、许可证及 SDK licenses 目录 |

其余间接依赖的具体版本和分发条款需按最终链接产物核对。随附文件是选定组件的声明汇编，未覆盖所有间接依赖。

## 图片与字体清单

对仓库 Resources 中的五个文件逐个计算 SHA-256，均与本机 Cocos2d-x 4.0 的 `templates/cpp-template-default/Resources` 同路径文件一致。

| 仓库文件 | 来源和实际用途 |
|---|---|
| CloseNormal.png、CloseSelected.png | 模板退出按钮的普通与选中状态，HelloWorldScene 引用 |
| HelloWorld.png | 模板示例画面，HelloWorldScene 引用 |
| fonts/Marker Felt.ttf | 模板标题字体，HelloWorldScene 引用 |
| fonts/arial.ttf | 模板附带字体，当前 Classes 中没有找到直接引用 |

正式启动入口为 AppDelegate → createMainMenuScene。GameScene 使用 DrawNode 绘制厨房和物品，菜单与 HUD 使用系统字体。项目仍编译 HelloWorldScene，构建时也会复制 Resources。

**授权边界。** [SDK 附带的素材声明](../LICENSE-artwork.txt) 没有逐一列明上述五个文件。文件同源只能确认来源，无法据此认定两款字体及全部图片可按引擎 MIT 许可再分发。公开发布前应核对授权，或从发布包中剔除未用且未确认授权的模板素材并复测。当前清单未删除任何资源。
