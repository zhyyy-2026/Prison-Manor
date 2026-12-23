"""Export the perimeter and a compact foliage table from evaluated instances."""
import csv
import gzip
import io
import json
import shutil
import sys
from collections import Counter
from pathlib import Path

import bpy

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from export_models import export, geometry, options, prepare_materials, read_part, sha256, verify

WALL = ("SM_Palisade_Wall", "SM_Palisade_Corner")
NAME = "15_Perimeter"


def placement_table(source, path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    with bpy.data.libraries.load(str(source), link=False) as (content, selected):
        selected.objects = sorted(n for n in content.objects if n.startswith(("GN_Iris_", "GN_Palisade_")))
    for obj in selected.objects:
        bpy.context.scene.collection.objects.link(obj)
    expected = Counter({obj.name: len(obj.data.vertices) for obj in selected.objects})
    seen = Counter()
    perimeter = []
    with path.open("wb") as raw, gzip.GzipFile(filename="", fileobj=raw, mode="wb", mtime=0) as zipped:
        with io.TextIOWrapper(zipped, newline="", encoding="utf8") as stream:
            writer = csv.writer(stream, lineterminator="\n")
            writer.writerow(("prototype", "x", "y", "z", "qx", "qy", "qz", "qw", "sx", "sy", "sz"))
            graph = bpy.context.evaluated_depsgraph_get()
            for inst in graph.object_instances:
                if not inst.is_instance or not inst.parent or inst.parent.name not in expected:
                    continue
                master = inst.instance_object.name
                seen[inst.parent.name] += 1
                world = inst.matrix_world
                if master in WALL:
                    perimeter.append((master, world.copy()))
                else:
                    xyz, q, scale = world.decompose()
                    values = (*xyz, q.x, q.y, q.z, q.w, *scale)
                    writer.writerow([master] + [format(v, ".9g") for v in values])
    if not perimeter or seen != expected:
        raise ValueError(f"Missing instances {expected - seen}, surplus instances {seen - expected}")
    print("Verified placements", sum(seen.values()), "perimeter", len(perimeter))
    return perimeter


def main():
    args = options()
    if args.only or args.resume:
        raise ValueError("Layout export always processes both the wall and the vegetation table")
    kinds = ["GLB", "FBX"] if args.format == "both" else [args.format]
    for kind in kinds:
        (args.output / kind).mkdir(exist_ok=True, parents=True)
    table = args.output / kinds[0] / "placements.csv.gz"
    walls = placement_table(args.source, table)
    prototypes = {obj.name: obj for obj in read_part(args.source, WALL)}
    for i, (master, matrix) in enumerate(walls):
        obj = bpy.data.objects.new(f"{master}_{i:03}", prototypes[master].data)
        bpy.context.scene.collection.objects.link(obj)
        obj.matrix_world = matrix
    for obj in prototypes.values():
        bpy.data.objects.remove(obj, do_unlink=True)
    bpy.context.view_layer.update()
    metrics = geometry()
    means = prepare_materials(bpy.context.scene.objects)
    files = {}
    for kind in kinds:
        folder = args.output / kind
        if folder != table.parent:
            shutil.copyfile(table, folder / table.name)
        path = folder / (NAME + "." + kind.lower())
        export(kind, path, means)
        files[kind] = path
    for kind, path in files.items():
        if args.check:
            verify(path, metrics)
        index = path.parent / "index.json"
        records = json.loads(index.read_text(encoding="utf8")) if index.exists() else {}
        records[NAME] = {
            **metrics, "source_triangles": metrics["triangles"], "file": path.name,
            "bytes": path.stat().st_size, "sha256": sha256(path), "reimported": args.check,
        }
        temp = index.with_suffix(".tmp")
        temp.write_text(json.dumps(records, sort_keys=True, indent=2) + "\n", encoding="utf8")
        temp.replace(index)
    print("DONE", NAME, metrics)


if __name__ == "__main__":
    main()
