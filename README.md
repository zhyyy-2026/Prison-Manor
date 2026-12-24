# Prison Manor · 监牢

**《魔法少女的魔女审判》非官方三维场景重制。**

### ▶ [gpt6.3还原魔裁建筑【完结篇｜附工程文件】（B 站）](https://www.bilibili.com/video/BV1x1UXzAEzZ/)

[![星空下的蓝色花田与石板路，点击观看《监牢》实机演示](Docs/VideoCover.jpg)](https://www.bilibili.com/video/BV1x1UXzAEzZ/)

*点击封面前往 B 站观看，片长 5 分钟。*

这个项目全程采用 **Vibe Coding**。我只负责提供参考图、描述需求，再根据实机效果提出修改意见。**其余制作工作全部由 AI 完成。**

**OpenAI GPT** 负责分析参考图中的透视与材质，设计场景布局。**OpenAI Codex** 用 Python 脚本在 **Blender** 中建模，在 **Unreal Engine 5** 中搭建场景、布置灯光，并用 C++ 实现自由漫游、开门和昼夜切换等交互。

[Windows 漫游与通用模型](https://github.com/zhyyy-2026/Prison-Manor/releases/tag/v1.1.0) · [UE5 工程与 Blender 源文件](https://github.com/zhyyy-2026/Prison-Manor/releases/tag/v1.0.0) · [四层导览图](Docs/Plans/README.md) · [仓库结构](#仓库结构)

## 下载哪个版本

| 用途 | 到哪里下载 | 需要的文件 |
| --- | --- | --- |
| 在 Windows 上自由漫游 | [v1.1.0](https://github.com/zhyyy-2026/Prison-Manor/releases/tag/v1.1.0) | 文件名含 `Windows` 的 01、02 两个 ZIP。无需安装 UE5 编辑器 |
| 在 Blender 中编辑模型 | [v1.0.0](https://github.com/zhyyy-2026/Prison-Manor/releases/tag/v1.0.0) | `Prison-Manor.blend`，用 Blender 5.3 打开，内嵌 79 张图像 |
| 在其他三维软件中导入 | [v1.1.0](https://github.com/zhyyy-2026/Prison-Manor/releases/tag/v1.1.0) | `Prison-Manor-GLB.zip` 或 `Prison-Manor-FBX.zip`，任选一种 |
| 修改场景和交互 | [v1.0.0](https://github.com/zhyyy-2026/Prison-Manor/releases/tag/v1.0.0) | 全部四个 UE5 包。编译独立版另需 [v1.1.0 的代码](https://github.com/zhyyy-2026/Prison-Manor/tree/v1.1.0/Windows) |

请在对应发行页的 **Assets** 下下载大文件。两个版本号区分下载内容，各自的源码压缩包均对应本仓库同一份代码与文档。GitHub 的 **Code → Download ZIP** 只包含仓库中的代码、工具、导览图和文档。各发行页的 `SHA256SUMS.txt` 用于核对该版本附件，在 PowerShell 中运行 `Get-FileHash .\文件名` 即可查看本地文件的 SHA-256。

## Windows 快速开始

1. 下载 [Windows 01](https://github.com/zhyyy-2026/Prison-Manor/releases/download/v1.1.0/Prison-Manor-Windows-01-of-02.zip) 和 [Windows 02](https://github.com/zhyyy-2026/Prison-Manor/releases/download/v1.1.0/Prison-Manor-Windows-02-of-02.zip)。
2. 对两个 ZIP 分别选择“全部解压”，两次指定**同一个空目录**。合并同名文件夹，保留两包中的全部文件。
3. 打开 `Prison Manor` 文件夹，双击 **`Prison Manor.exe`**。请保留旁边的 `Engine` 和 `PrisonManor` 子目录。首次启动可能需要等待。

建议使用支持 DirectX 12 的 64 位 Windows 电脑。若提示缺少 Visual C++ 运行库，可使用包内 `Engine\Extras\Redist\en-us\vc_redist.x64.exe`。若提示游戏数据缺失，请先检查两个 ZIP 是否解压到了同一目录。

| 操作 | 按键 |
| --- | --- |
| 环顾、移动、加速 | 鼠标、W A S D、按住左 Shift |
| 开门 | 大多数门靠近时自动打开 |
| 电梯、通风口、竖井 | 面向机关，按提示分次按 E |
| 切换昼夜 | T |
| 飞行、上升、下降 | F、空格、左 Ctrl |
| 回玄关、查看英文按键提示、退出 | R、H、Esc |

第一次探索可先走玄关东侧的主梯，经过 48 号门进入二楼大厅。详细路线见[楼层导览](Docs/Plans/README.md)，其中标出了隐藏通道和机关。

## 仓库结构

下图列出仓库的主要目录和文件。完整 UE5 工程、Blender 源文件、FBX / GLB 模型和 Windows 漫游版请从[对应发行版](#下载哪个版本)下载。

```text
Prison-Manor/
├── Docs/                     导览与制作文档
│   ├── Plans/                四层平面图、路线和机关位置
│   ├── VideoCover.jpg        B 站视频封面
│   ├── CHANGELOG.md          版本记录
│   ├── CONTRIBUTING.md       维护状态与二次创作说明
│   └── Workflow.md           建模案例与画面验收方法
├── Tools/                    模型与导览图制作工具
│   ├── Models/               FBX、GLB 导出和植被还原脚本
│   ├── Plans/                从场景和门位数据生成楼层图
│   └── Workflow/             石拱建模脚本和离线画面对比工具
├── Windows/                  Windows 漫游版工程模板与构建工具
│   ├── Source/               移动、门、电梯、昼夜切换等 C++ 逻辑
│   ├── Config/               UE5 配置模板
│   ├── Tools/                地图准备、运行配置和 ZIP 分包脚本
│   ├── PrisonManor.uproject  独立版工程模板
│   ├── BuildPlayer.ps1       构建入口
│   └── README.md             编译、打包和验证步骤
├── README.md                 项目介绍与下载说明
├── AGENTS.md                 使用 AI 继续开发时的工程与验证规范
├── LICENSE.md                视频与动画、原创美术资产及代码的使用许可
└── THIRD_PARTY_NOTICES.md    第三方声明与素材清单
```

## 创作者与开发者

**通用模型**　FBX 与 GLB 各含 27 个模块，保留基础材质、顶点色和 UV。先导入 `01_Foyer` 检查比例和朝向。需要完整图像和 Blender 节点时请用 `.blend`。植被位置单独保存，详见[导入、导出与植被还原](Tools/Models/README.md)。

**编辑器工程**　将 `Prison-Manor-UE5-01-of-04.zip` 至 `Prison-Manor-UE5-04-of-04.zip` 四个文件分别解压到同一目录。在合并后的工程文件夹中，用 UE 5.8 打开唯一的 `.uproject` 文件，点击播放。压缩包内的工程文件沿用原名，以保留资源引用。测试环境为 Windows 和 UE 5.8.4，启用了 Python Editor Script Plugin 和 Editor Scripting Utilities。

也可以在工程文件夹中打开 PowerShell，将引擎路径替换为本机路径后启动。

```powershell
$editor = '<UE_5.8>\Engine\Binaries\Win64\UnrealEditor.exe'
$project = Get-ChildItem -File -Filter *.uproject
& $editor $project.FullName -game -ManorPlay -EnablePython -d3d12 -NoLiveCoding
```

**独立版工程**　`Content/Manor` 包含地图、模型、材质、贴图和音效。v1.0.0 的编辑器交互和门位数据在 `Content/Python`。独立版在单独的工程副本中使用 `Windows/Source` 的 C++ 交互。仓库中的 `Windows/PrisonManor.uproject` 是构建模板，完整步骤见 [Windows 构建与验证](Windows/README.md)。

可编辑工程保留了已经导入的资源，移除了制作电脑上的原始素材路径和本机配置令牌。重新导入资源时需选择对应的 FBX 或贴图。

## 使用许可

- **[视频与动画](LICENSE.md#视频与动画商业使用补充授权)**　使用本项目可授权的原创内容，成片或发布说明中只需署名 `yuzhouge`。平台收益、广告赞助、付费委托和成片销售均可，无需另行申请或公开工程、源码。
- **[原创美术资产](LICENSE.md#原创美术资产许可)**　适用 CC BY-NC-SA 4.0。作者署名写 `yuzhouge`，免附项目来源。分享时仍须保留许可说明、标注修改，分享改编资产时须按相同方式共享。
- **[原创代码](LICENSE.md#原创代码许可)**　适用项目专用非商业许可。分发源码或程序时须保留 `zhyyy-2026`、项目名、仓库链接和代码许可全文，并标注改动。

以上授权同样适用于 [v1.0.0 和 v1.1.0 的相应原创部分](LICENSE.md#历史版本补充授权)。工程、模型、材质和代码本身仍限非商业分发，商业游戏等其他商业用途须另获授权。原作素材、UE5 引擎、第三方内容及调用 Blender Python API 的脚本均另见[第三方声明](THIRD_PARTY_NOTICES.md)。

## 制作与协作

- [四层平面图与路线说明](Docs/Plans/README.md) · [一楼](Docs/Plans/1F.png) · [二楼](Docs/Plans/2F.png) · [地下一层](Docs/Plans/B1.png) · [地下二层](Docs/Plans/B2.png)
- [制作流程、提示词示例与画面对比](Docs/Workflow.md) · [石拱建模脚本](Tools/Workflow/stone_arch.py) · [导览图生成方法](Tools/Plans/README.md)
- [维护状态与二次创作](Docs/CONTRIBUTING.md) · [使用 AI 继续开发](AGENTS.md) · [版本记录](Docs/CHANGELOG.md)

## Credits / 制作名单

- **Vibe Coding（需求与反馈）**　[zhyyy-2026](https://github.com/zhyyy-2026)
- **参考图分析与场景设计**　OpenAI GPT
- **三维建模、场景搭建与程序开发**　[OpenAI Codex](https://github.com/codex)
- **原作**　《魔法少女的魔女审判》
- **开发工具**　Unreal Engine 5、Blender

本项目与 OpenAI、Epic Games 及原作权利方无官方合作或隶属关系。
