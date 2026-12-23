# Prison Manor · 监牢

## 通用模型

优先用 GLB 预览，需接入 FBX 工作流时选择 FBX。两种包包含同一批静态模型，选择其中一个即可。首次试用可只导入 `01_Foyer`，检查楼梯、栏杆和门的比例及顶点色。

## 组装场景

- 部件使用共同的世界坐标。导入时保持原点和单位，避免逐件居中或归一化。多文件模块需同时导入其所有编号分片。
- 编号 01 至 14 的 25 个文件包含 836 个静态网格对象，涵盖建筑、门窗、陈设、地形等。编号 15 的外围墙已按原位置放置 598 段墙和 4 个转角。
- `90_FoliageMasters` 是 44 个原型的素材库，包括植被、替代细节级别及外围墙原型。直接并入场景会使原型在原点叠放。要还原植被，请按照下一节操作。
- 启用顶点色显示。GLB 使用 `COLOR_0`。FBX 材质带近似底色，支持顶点色的工具可将顶点 RGB 直接接到基础色。导出保留 UV 和材质名称，顶点透明度通道中的原始遮罩已转为不透明值，部分玻璃使用近似透明度。
- 这两个包没有附带图像贴图、复杂着色节点、相机、灯光或 UE5 交互。需要完整材质时使用原版 `Prison-Manor.blend`。使用模型前请查阅[许可总览](https://github.com/zhyyy-2026/Prison-Manor-Release/blob/main/LICENSE.md)和[第三方说明](https://github.com/zhyyy-2026/Prison-Manor-Release/blob/main/THIRD_PARTY_NOTICES.md)。随包的植被还原脚本另有说明，未包含在项目非商业代码许可内。

## 还原植被

`placements.csv.gz` 存放 258,430 个实例。每行依次记录原型名、世界坐标 XYZ（米，Z 轴向上）、旋转四元数 XYZW 和缩放 XYZ。脚本按原型创建 27 组几何节点实例，保留共享网格，避免复制几十万个独立对象。

在解压后的模型目录运行以下命令。需已安装 Blender 5.3，且终端能找到 `blender` 命令。使用 FBX 包时将后缀换为 `.fbx`。输出文件需使用新名称。

```powershell
blender --background --factory-startup --disable-autoexec --threads 2 --python-exit-code 1 --python restore_vegetation.py -- 90_FoliageMasters.glb Vegetation.blend
```

打开生成的 `Vegetation.blend`，再按需导入 01 至 15 的场景部件。原型在文件里保持隐藏。其他引擎可读取同一张表自行实例化，注意转换坐标系和单位。

## 从源模型重新导出

从 [Prison-Manor 发行版](https://github.com/zhyyy-2026/Prison-Manor-Release/releases) 获取 `Prison-Manor.blend`，放入仓库的 `Tools/Models` 目录。以下命令会创建 `Output/GLB` 和 `Output/FBX` 并覆盖其中同名模块，源文件保持不变。

```powershell
blender --background --factory-startup --disable-autoexec --threads 2 --python-exit-code 1 --python export_models.py -- Prison-Manor.blend Output --check
blender --background --factory-startup --disable-autoexec --threads 2 --python-exit-code 1 --python export_layout.py -- Prison-Manor.blend Output --check
```

- 两条命令均可加 `--format GLB` 或 `--format FBX`。仅导出指定静态模块时，在第一条命令末尾加 `--only 01_Foyer 03_Openings`。
- `parts.json` 指定静态部件及原型的对象清单。修改模型名称、增删部件或调整父子关系时同步维护清单。外围墙和植被位置由第二条命令直接读取几何节点生成的实例。
- 仅在源模型、脚本及清单均未变更时，第一条命令可加 `--resume` 续跑。此选项按输出文件校验值跳过已完成的模块。
- `--check` 会回读每个文件，核对网格对象、三角面、带 UV 和顶点色的对象数量。结果与 SHA-256 写入各目录的 `index.json`。压缩包内的 `SHA256SUMS.txt` 用于核对解压后的文件。
- 本次转换时，Blender 的网格校验在工作副本中移除了 1,227 个无效面，分布于 `06_Service_1`、`08_Rooms`、`12_Interiors_1`、`13_Ornament_2`。FBX 导出器会对部分共享网格提示材质索引警告，已回读检查对应围墙及室内构件的材质槽。
