# Prison Manor · Windows 独立版

如果只想游览，直接下载 [v1.1.0 的两个 Windows ZIP](https://github.com/zhyyy-2026/Prison-Manor-Release/releases/tag/v1.1.0)，按[首页说明](../README.md)解压。以下步骤供需要自己编译的开发者使用。

## 准备材料

1. 从 [v1.0.0](https://github.com/zhyyy-2026/Prison-Manor-Release/releases/tag/v1.0.0) 下载 `Prison-Manor-UE5-01-of-04.zip` 至 `Prison-Manor-UE5-04-of-04.zip`。核对该页的 `SHA256SUMS.txt`，将四包解压并合并。找到直接包含 `.uproject`、`Config` 和 `Content` 的文件夹。其名称可以沿用旧版原名。
2. 获取 [v1.1.0 源代码](https://github.com/zhyyy-2026/Prison-Manor-Release/tree/v1.1.0)，保留仓库目录结构。`Windows/PrisonManor.uproject` 是脚本使用的工程模板，场景在上一步的四个包中。
3. 参考构建环境为 64 位 Windows、UE 5.8.4、Visual Studio 2022、MSVC 14.44、Windows SDK 10.0.22621 和 .NET Framework SDK。安装 UE 所需的 C++ 游戏开发工具。准备地图时需要引擎的 Python Editor Script Plugin 和 Editor Scripting Utilities。生成发行 ZIP 时另用 Python 3.11 或更新版本。
4. 选择可写、路径较短的独立输出目录。仓库和输出目录路径不要包含空格。建议输出目录和 UE 安装在同一个盘，让引擎将安装目录写为相对路径。请给工程副本、编译中间文件、引擎缓存和最终压缩包留出空间。

## 编译

在仓库根目录用 PowerShell 运行。先把示例中的三个位置换成本机路径。

```powershell
$sourceProject = '<含唯一 .uproject 的源工程文件夹>'
$engineRoot = '<包含 Engine 子目录的 UE_5.8 文件夹>'
$outputRoot = '<新建的独立输出目录>'
.\Windows\BuildPlayer.ps1 -Project $sourceProject -EngineRoot $engineRoot -OutputRoot $outputRoot
```

脚本确认源工程中的配置、地图、门位表和至少 2,653 个资产存在，再创建 `PrisonManor` 副本。它仅从源工程复制场景、配置、门位表和工程描述文件，不需要制作电脑上的工作目录。`Tools/PrepareMap.py` 在副本上为日照相关灯光添加标记，保存松树材质的 Nanite 使用标志。`Tools/StageRuntime.ps1` 再写入运行时配置和 C++ 模块。最后由 UE 完成 Win64 Shipping 编译和打包。输出的入口是 `Output\Windows\PrisonManor.exe`。

仅修改运行时代码时，可在同一命令后加 `-Resume` 重用已经准备好的副本。修改地图、门位表、源配置或地图准备脚本后，请选用新的输出目录完整构建。若中途退出且准备标记尚未写完，也应改用新目录。

## 交互实现

编辑器版使用 `Content/Python/init_unreal.py`。独立程序使用 C++ 实现交互，只读取 `Content/Python/Paths.json`，不依赖编辑器的 Python 环境。参考 [Epic 的编辑器 Python 说明](https://dev.epicgames.com/documentation/en-us/unreal-engine/scripting-the-unreal-editor-using-python)。

| 代码 | 功能 |
| --- | --- |
| [ManorMode](Source/PrisonManor/Private/ManorMode.cpp) | 输入、提示、快速机位、回到玄关和自动自检 |
| [ManorWalk](Source/PrisonManor/Private/ManorWalk.cpp) | 贴地行走、阶梯缓冲、墙面滑移和飞行切换 |
| [ManorDoors](Source/PrisonManor/Private/ManorDoors.cpp) | 自动门、锁门和水屋暗道 |
| [ManorLift](Source/PrisonManor/Private/ManorLift.cpp) | 电梯、折叠门、通风口和冷冻室 |
| [ManorCord](Source/PrisonManor/Private/ManorCord.cpp) | 淋浴室与焚烧炉室之间的竖井、盖板和绳索 |
| [ManorLighting](Source/PrisonManor/Private/ManorLighting.cpp) | 星空、日照、窗光和昼夜还原 |

## 生成可分发的两个 ZIP

打包前请阅读[许可总览](../LICENSE.md)，在包含许可文件的仓库根目录运行下方命令。核对 01 包内的 `LICENSE.md`、`LICENSE-ASSETS.md`、`LICENSE-CODE.md`、`LICENSES.md`、`THIRD_PARTY_NOTICES.md` 和 `NOTICES.txt`。分发整包前还须确认引擎和第三方内容的使用权限。

```powershell
python .\Windows\Tools\ZipPlayer.py "$outputRoot\Output\Windows" "$outputRoot\Downloads"
```

UE 的 `MaxIoStorePartitionSizeMB=1280` 控制游戏数据的分卷大小。脚本将运行文件和首个分卷放进 01，其余数据分卷放进 02，保留两个包内相同的目录树。它还会附上中文使用说明和许可文件，检查压缩包可读性并输出 SHA-256。请使用新的压缩包目录，避免覆盖旧的发行文件。

## 验证交付文件

1. 将两个 ZIP 分别解压到同一空目录。从解压后的 `Prison Manor` 文件夹启动 `Prison Manor.exe`。在该文件夹打开 PowerShell 可运行下方命令。
2. 当自检结束后，在 `%LOCALAPPDATA%\PrisonManor\Saved` 中检查新生成的 `ManorCheck.txt`。如果使用了自定义保存目录，也可在工程的 `Saved` 下查找。文件时间应晚于本次启动，末行为 `RESULT PASS`。程序退出码本身不足以判断测试是否通过。

```powershell
& '.\Prison Manor.exe' -ManorVerify -windowed -ResX=1280 -ResY=720 -d3d12
```

自检逐一检查登记门扇的开启、关闭或锁定状态，覆盖水屋暗道、昼夜参数、四段声音资源载入、玄关地面，以及电梯、通风口和竖井的往返。楼层图的 49 处门位包括 2 个常开通道，因此运行时登记 47 处，其中 46 处自动开启，1 处上锁。

**人工复查**　正常启动并按 H 查看按键。分别从正面及侧面冲过双开门，观察接缝。切换昼夜后返回白天，检查窗外和室内灯光。到控制室侧面向格栅按 E 拆盖，再按 E 穿过通风口。进入竖井时按提示分次按 E，确认能从另一侧返回。按 R 回玄关，按 Esc 退出。另找未安装 UE 的电脑测试首次启动。自动自检不覆盖画面、帧率、键盘手感、实际音效播放或全部路线。

[项目首页](../README.md) · [楼层导览](../Docs/Plans/README.md) · [维护状态](../CONTRIBUTING.md)
