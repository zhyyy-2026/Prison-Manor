# Prison Manor 素材与第三方说明

## 项目与原作

Prison Manor 采用 Vibe Coding 方式制作。[zhyyy-2026](https://github.com/zhyyy-2026) 提供参考图、需求和实机反馈，OpenAI GPT 分析参考图并设计场景，OpenAI Codex 完成三维建模、场景搭建和程序开发。开发工具为 Unreal Engine 5 和 Blender。原作是《魔法少女的魔女审判》。

本项目为非官方三维场景重制，与 OpenAI、Epic Games 及原作权利方无官方合作或隶属关系。以下清单列出使用线索和待核实项目，不能据此推定第三方同意他人提取、改编或再次分发。

## 排除项与组合使用

下列内容不在[资产许可](LICENSE.md#原创美术资产许可)、[代码许可](LICENSE.md#原创代码许可)或[视频与动画商业使用补充授权](LICENSE.md#视频与动画商业使用补充授权)内。视频和动画中出现的原画、音乐、角色等也须核对相应权利。

| 内容 | 使用前应核对的事项 |
| --- | --- |
| 《魔法少女的魔女审判》原作 | 原作名称与标识、角色、设定、场景原画、CG、截图、对白、音乐和音效等相关权利归各权利人。即使项目中只使用了局部、放大版或重绘版本，也需核实原作权利。 |
| Unreal Engine 5 | 引擎源码、二进制、编辑器、插件、示例和随附资源受各自条款约束。使用和发布前核对适用版本的 [Unreal Engine EULA](https://www.unrealengine.com/eula/unreal) 及[内容许可协议](https://www.unrealengine.com/eula/content)。 |
| 外部作品、素材库及来源未明的部分 | 包括外部插画、照片、字体、录音和可能使用的 Fab、Megascans 等资源。依据各自许可使用。未取得授权且无法律依据时，请勿提取、随包发布或转授。 |
| 工具及运行库 | Blender、Python、NumPy、Pillow、Microsoft 运行库等各自适用其条款。运行程序或脚本所需的依赖不因本项目引用而改用项目许可。Windows 包内请保留 `NOTICES.txt` 中的 FreeType 等声明。 |

**UE5 与相同方式共享。** [Epic 引擎协议第 6(c) 条](https://www.unrealengine.com/eula/unreal)限制可能使引擎受其他条款约束的组合，并列举了 CC BY-SA。将 CC BY-NC-SA 资产与 UE5 组合使用或分发时，需要另行核实兼容性。项目授权不改变引擎条款。无法同时遵守时，应先向相应权利人取得独立授权或替换相关内容。

### Blender Python 脚本

根据 [Blender 官方许可说明](https://www.blender.org/about/license/)，发布调用其 Python API 的脚本涉及 GPL 兼容要求。以下脚本及其旧版副本均不在本项目的代码许可或视频与动画补充授权内。对外分发前需先解决许可兼容问题。

- `Tools/Models/export_layout.py`
- `Tools/Models/export_models.py`
- `Tools/Models/restore_vegetation.py`，包括 v1.1.0 的 FBX、GLB 随包副本
- `Tools/Plans/sections.py`
- `Tools/Workflow/stone_arch.py`

原创模型与图像的授权独立于脚本，详见[许可总览](LICENSE.md)。

## v1.1.0 衍生包

- Windows 版使用下列 v1.0.0 工程中的场景及相关资源。另附 C++ 漫游程序、UE5 运行所需组件、Microsoft 运行库安装包和引擎生成的 `NOTICES.txt`。请保留这些文件及其各自的声明。Windows 01 包内附[项目许可](LICENSE.md)、本声明及 `NOTICES.txt`。源代码、制作示例和导览图随[对应版本的仓库](https://github.com/zhyyy-2026/Prison-Manor/tree/v1.1.0)提供。
- FBX 和 GLB 各含 27 个模块，来自下列 Blender 模型。附植被位置与还原脚本，未附 79 个图像数据块。模型的外观、材质名称和顶点颜色仍与源模型有关。
- 下方清单按源工程归类。打包时 UE5 会筛选和转换资源，源文件数量不等于独立程序实际装载的文件数量。

## v1.0.0 源文件清单

本次核对的是 [v1.0.0](https://github.com/zhyyy-2026/Prison-Manor/releases/tag/v1.0.0) 的四个 UE5 压缩包及 `Prison-Manor.blend`。下文使用资源短名，不包含制作电脑上的绝对路径。

| 发行内容 | 已核对的内容 |
| --- | --- |
| UE5 工程 | 四个包合计 2,660 个互不重名的文件。包含 2,653 个 `.uasset`、1 个地图、3 个配置文件、1 个 Python 脚本、1 个 JSON 文件和 1 个工程描述文件 |
| Blender 模型 | 1,066 个对象、734 个网格、206 个材质、79 个内嵌图像数据块。完整图像名称见下方清单 |

压缩包目录中未见独立的原画、音乐或录音文件。图像和声音可随 UE5 资产或 Blender 数据块保存，所以仍需检查下面列出的内容。UE5 和 Blender 中的同名资源可能对应同一份素材，数量不宜相加。

## 图像与场景素材

README 的[星空花田封面](Docs/VideoCover.jpg)取自 yuzhouge 发布的 [B 站视频](https://www.bilibili.com/video/BV1x1UXzAEzZ/)，用于展示项目并链接至原视频。画面中的蓝色星云图见下表。

下表省略了 UE5 资源的 `.uasset` 后缀。制作记录可帮助定位原始内容，具体作者、授权来源及要求的署名文本仍需逐项补齐。

| 资源或组别 | 已知用途和来源线索 | 待补充 |
| --- | --- | --- |
| `T_Fete_Fireworks`、`T_Hanabi_Print` | 一楼会客厅烟花挂画。工程和 Blender 中均保留两版，后者是维护者提供的 4096 × 2048 放大版 | 原画作者、出处、放大加工及随源文件分享的范围 |
| `T_Sidereal_BlueNebula` | 夜间星空，使用维护者提供的蓝色星云图。该名称见于 UE5 包 | 原始图像出处，能否作为可提取贴图分发 |
| `StairArt` | 楼梯、走廊等处的挂画使用参考图中不同区域 | 原图与画面内容的来源，裁切和内嵌使用条件 |
| `Indigo`、`T_Pine_Rose` | 制作记录分别提及原画局部纹理和参考图中的彩窗纹样 | 原画名称、作者，以及取样、补绘和再分发的范围 |
| `Control`、`Duct`、`Freezer`、`Gate`、`Lift` | 同名场景图像保存在 UE5 工程和 Blender 中 | 核实每张图像来源、用途以及是否可随可编辑工程提供 |
| `T_Winter_Moonmere`、`T_Vesper_Came`、`T_Vesper_Relief_N` 等 | 挂毯、装饰图案及衍生贴图 | 区分自行绘制、程序生成和外部输入，补齐外部输入的来源 |
| 模型、材质和其余贴图 | 包含建筑、家具、植被、织物、石材及木材等 | 对照制作记录逐组确认。若使用 Fab、Megascans 或其他素材库，补充商品名、作者、资源链接、适用条款版本与分发范围 |

目前未从压缩包目录名识别出独立的 Fab 或 Megascans 目录。经重命名、合并或烘焙的内容仍需依据原始制作记录核实。

## 音效

UE5 工程中识别到四个音效资源。本地制作记录中存在对应的程序合成和导入脚本，以下是追溯线索。发行包中没有单独附送这些合成脚本。

| UE5 资源 | 制作记录 |
| --- | --- |
| `A_Cord_Step`、`A_Cord_Travel`、`A_Cord_Unseal` | Cord 工具生成三段 48 kHz 单声道音效。合成脚本注明无需录音、采样包或外部脉冲响应 |
| `A_Escapement_Lift` | Escapement 工具以程序合成机械电梯音效，经 `LiftWind.wav` 导入 |

以上音效未纳入项目许可或视频与动画补充授权，需另行确认作者及允许的复用方式。如后续单独分发合成工具，请同时记录其依赖与适用条款。

## Blender 内嵌图像

<details>
<summary>展开全部 79 个数据块名称（21 个 .png、58 个 .tga）</summary>

下列名称来自发行版 Blender 文件。名称中的竖线和前缀属于数据块名称。计数按数据块统计，多个数据块可能共用相同画面。

```text
Control.png
Duct.png
Freezer.png
Gate.png
Indigo.png
Lift.png
Orchid | T_Fern_Plaster.tga
Orchid | T_Fern_Stone.tga
Orchid | T_Fern_Velvet.tga
Orchid | T_Orchid_Contact.tga
Orchid | T_Thistle_Weave.tga
StairArt.png
T_Aster_Brass.tga
T_Aster_Velvet.tga
T_Aster_Walnut.tga
T_Cinder_Brass.tga
T_Cinder_Iron.tga
T_Cinder_Screen.tga
T_Cinder_Stone.tga
T_Cinder_Walnut.tga
T_Fern_Braid.tga
T_Fern_Brass.tga
T_Fern_Fabric.tga
T_Fern_Rug.tga
T_Fern_Tapestry.tga
T_Fern_Walnut.tga
T_Fete_Fireworks.png
T_Flue_Chalk.tga
T_Flue_Cover.tga
T_Flue_Duct.tga
T_Flue_Floor.tga
T_Flue_Furnace.tga
T_Flue_Iron.tga
T_Flue_Paint.tga
T_Flue_Pipe.tga
T_Flue_Plaster.tga
T_Hanabi_Print.png
T_Iris_Braid.tga
T_Iris_Brass.tga
T_Iris_Damask.tga
T_Iris_Glass.tga
T_Iris_Plaster.tga
T_Iris_Rug.tga
T_Iris_Stone.tga
T_Iris_Walnut.tga
T_Lapis_Braid.tga
T_Lapis_Brass.tga
T_Lapis_Damask.tga
T_Lapis_Rug.tga
T_Lapis_Stone.tga
T_Lapis_Walnut.tga
T_Opal_Brass.tga
T_Opal_Damask.tga
T_Opal_Fabric.tga
T_Opal_Plaster.tga
T_Opal_Stone.tga
T_Opal_Walnut.tga
T_Vesper_Came.png
T_Vesper_Relief_N.png
T_Walnut_Brass.tga
T_Walnut_Lime.tga
T_Walnut_Velvet.tga
T_Walnut_Walnut.tga
T_Winter_Moonmere.png
Violet | T_Aster_Rug.tga
Violet | T_Fern_Plaster.tga
Violet | T_Fern_Stone.tga
Violet | T_Fern_Velvet.tga
Violet | T_Thistle_Weave.tga
Violet | T_Violet_Contact.tga
fgtextures_T_Ashlar_Color.png
fgtextures_T_Ashlar_Masks.png
fgtextures_T_Ashlar_Normal.png
fgtextures_T_Cut_Color.png
fgtextures_T_Cut_Masks.png
fgtextures_T_Cut_Normal.png
fgtextures_T_Oak_Color.png
fgtextures_T_Oak_Masks.png
fgtextures_T_Oak_Normal.png
```

</details>

## 后续版本

每次新增或替换素材时，记下资源名、原作者、原始来源、使用方式、授权范围、要求保留的声明及对应发行版本。制作独立应用时，另行核对该版本实际打包的运行时组件、第三方库与随附声明。若对外发布对比图或制作教程，另列其中使用的参考原画、截图和外部示例。
