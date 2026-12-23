# Prison Manor · 监牢楼层导览生成工具

这组工具读取 Blender 场景和 UE 工程中的门位配置，输出 [四张楼层平面图](../../Docs/Plans/README.md)。不需要启动 UE 编辑器，工具也不会保存或改写 Blender 场景。

## 准备素材

下载项目 [v1.0.0 发行版](https://github.com/zhyyy-2026/Prison-Manor-Release/releases/tag/v1.0.0) 的 `Prison-Manor.blend` 和 UE5 工程。以下命令从仓库根目录运行，示例中素材存放在仓库外的 `..\assets` 目录。脚本会自动查找其中含有门位配置的 UE5 工程目录，保留解压后的原目录名即可。

```text
assets/
├── Prison-Manor.blend
└── <UE5 工程目录>/
    └── Content/Python/Paths.json
```

已在 Windows、Blender 5.3、Python 3.14、NumPy 2.5 和 Pillow 13 环境生成。第一步使用 Blender 自带的 Python 和 NumPy。第二步使用系统 Python，需安装 NumPy 和 Pillow，并能找到微软雅黑、微软雅黑粗体、Arial Bold 和 Times New Roman 字体。其他环境可调整 `draw_plans.py` 顶部的字体文件名，并检查文字是否越界。

## 生成图片

在 PowerShell 中运行以下命令。如果 `blender` 不在搜索路径中，请使用本机 Blender 可执行文件的完整路径。

```powershell
python -m pip install numpy pillow
$assets = Resolve-Path '..\assets'
$paths = @(Get-ChildItem -Path "$assets\*\Content\Python\Paths.json" -File)
if ($paths.Count -ne 1) { throw '请确认素材目录中恰有一份 UE5 工程' }
$cuts = Join-Path $env:TEMP 'Prison-Manor-sections.npz'
blender --background --factory-startup --disable-autoexec --threads 2 "$assets\Prison-Manor.blend" --python-exit-code 1 --python .\Tools\Plans\sections.py -- "$cuts"
if ($LASTEXITCODE -ne 0) { throw '模型剖切失败' }
python .\Tools\Plans\draw_plans.py "$cuts" $paths[0].FullName --out "$env:TEMP\Prison-Manor-Plans"
```

预览图保存在临时目录 `Prison-Manor-Plans` 中。检查完毕后，省略最后一行的 `--out` 及其路径再运行，即可覆盖 `Docs/Plans` 下四张同名 PNG。`.npz` 是可重新生成的中间文件，无需提交。

## 坐标与校验

图上向右对应 Blender 和 UE 的 +X，向上对应 Blender 的 +Y 和 UE 的 −Y。模型及门位数据使用米。网格每格 5 米，边缘标签每 10 米标一次。`sections.py` 按世界坐标中的 Z 高度截取静态网格的三角形，忽略关闭渲染的对象。脚本读取基础网格，没有求值修改器和运行时动画。

| 图纸 | 剖切 Z 值（米） | v1.0.0 门位数 |
| --- | ---: | ---: |
| 1F | 1.55 | 20 |
| 2F | 5.75 | 9 |
| B1 | −2.10 | 18 |
| B2 | −6.98 | 2 |

`draw_plans.py` 按每条门记录的 Z 值分层，使用 X、Y 和原始编号标记位置。重复门号、超出图幅的门和缺少楼层剖切数据都会触发报错。生成后核对终端打印的门位数，再放大查看门号是否对正洞口、文字是否遮住通道。

修改模型布局时，请同步复核 `sections.py` 中的剖切高度和取景范围，以及 `draw_plans.py` 中的图幅、室外裁切、房间底色、标注、挑空、楼梯和机关位置。楼层变化还需要检查 `load_doors` 的分层阈值。通行测试仍需在实际游戏中完成。
