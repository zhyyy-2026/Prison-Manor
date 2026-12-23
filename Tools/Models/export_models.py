"""Static interchange modules for the Prison Manor Blender scene."""
import argparse
import collections
import hashlib
import json
import re
import struct
import sys
import time
from pathlib import Path

import bpy
import numpy as np


def options():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--format", choices=("GLB", "FBX", "both"), default="both")
    parser.add_argument("--only", nargs="+", help="Part names from parts.json")
    parser.add_argument("--check", action="store_true", help="Re-import each file after export")
    parser.add_argument("--resume", action="store_true", help="Skip completed files after checking their hashes")
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:])
    args.source = args.source.resolve(strict=True)
    args.output = args.output.resolve()
    if not bpy.app.background or bpy.data.filepath or args.source.suffix.lower() != ".blend":
        parser.error("Use a fresh Blender background session and pass the .blend path after --")
    return args


def sha256(path):
    with path.open("rb") as src:
        return hashlib.file_digest(src, "sha256").hexdigest()


def read_part(source, names):
    # Append only these meshes. A full scene load plus both exporters can
    # exhaust RAM. The source stays on disk and is never saved by this script.
    bpy.ops.wm.read_factory_settings(use_empty=True)
    with bpy.data.libraries.load(str(source), link=False) as (items, selected):
        missing = set(names) - set(items.objects)
        if missing:
            raise KeyError(f"Missing meshes: {sorted(missing)}")
        selected.objects = list(names)
    for obj in selected.objects:
        if obj.type != "MESH" or obj.modifiers or not obj.data.polygons:
            raise ValueError(f"Not a static mesh: {obj.name}")
        if obj.parent and obj.parent.name not in names:
            raise ValueError(f"Missing parent of {obj.name}: {obj.parent.name}")
        obj.hide_render = obj.hide_viewport = False
        bpy.context.scene.collection.objects.link(obj)
    bpy.context.view_layer.update()
    return list(selected.objects)


def geometry():
    objects = [obj for obj in bpy.context.scene.objects if obj.type == "MESH"]
    return {
        "objects": len(objects),
        "triangles": sum(len(obj.data.loops) - 2 * len(obj.data.polygons) for obj in objects),
        "uv_objects": sum(bool(obj.data.uv_layers) for obj in objects),
        "colored_objects": sum(bool(obj.data.color_attributes) for obj in objects),
    }


def prepare_materials(objects):
    # Prison Manor stores the visible pigments in corner VColor. Packed shader
    # channels are not diffuse textures. Preserve RGB and UVs without attaching
    # the source images, and derive a fallback for FBX viewers ignoring colors.
    means = collections.defaultdict(lambda: np.zeros(4))
    for mesh in {obj.data for obj in objects}:
        layer = mesh.color_attributes.get("VColor")
        if not layer or layer.domain != "CORNER" or not mesh.uv_layers:
            raise ValueError(f"Missing corner colors or UVs on {mesh.name}")
        mesh.color_attributes.render_color_index = mesh.color_attributes.find(layer.name)
        rgb = np.empty((len(layer.data), 4), dtype=np.float32)
        layer.data.foreach_get("color", rgb.ravel())
        # In the source alpha is a shader mask, not geometric transparency.
        rgb[:, 3] = 1
        layer.data.foreach_set("color", rgb.ravel())
        idx = np.empty(len(mesh.polygons), dtype=np.int32)
        mesh.polygons.foreach_get("material_index", idx)
        if len(mesh.loops) != 3 * len(idx):
            raise ValueError(f"Expected triangles on {mesh.name}")
        counts = np.bincount(idx, minlength=len(mesh.materials))
        channels = [np.bincount(idx, channel, minlength=len(counts)) for channel in rgb[::3, :3].T]
        for slot, material in enumerate(mesh.materials):
            if material and counts[slot]:
                means[material] += [x[slot] for x in channels] + [counts[slot]]
    for mat in bpy.data.materials:
        tree = mat.node_tree
        if not tree:
            continue
        old = next((n for n in tree.nodes if n.type == 'BSDF_PRINCIPLED'), None)
        roughness = old.inputs['Roughness'].default_value if old else 0.5
        metallic = old.inputs['Metallic'].default_value if old else 0.0
        tree.nodes.clear()
        output = tree.nodes.new('ShaderNodeOutputMaterial')
        shader = tree.nodes.new('ShaderNodeBsdfPrincipled')
        tree.links.new(shader.outputs[0], output.inputs['Surface'])
        shader.inputs['Roughness'].default_value = roughness
        shader.inputs['Metallic'].default_value = metallic
        shader.inputs['Base Color'].default_value = (1, 1, 1, 1)
        if re.search(r'glass|glazing|clear panes', mat.name, re.I):
            shader.inputs['Alpha'].default_value = 0.30
            mat.surface_render_method = 'BLENDED'
    return means


def export(kind, path, means):
    if kind == "GLB":
        result = bpy.ops.export_scene.gltf(
            filepath=str(path), check_existing=False, export_format="GLB",
            export_animations=False, export_cameras=False, export_lights=False,
            export_skins=False, export_morph=False, export_vertex_color="ACTIVE",
            export_active_vertex_color_when_no_material=True, export_extras=False,
            export_image_format="NONE",
        )
    else:
        for mat, totals in means.items():
            color = (*np.clip(totals[:3] / totals[3], 0, 1), 1.0)
            mat.diffuse_color = color
            if mat.node_tree:
                shader = next(n for n in mat.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
                shader.inputs['Base Color'].default_value = color
        result = bpy.ops.export_scene.fbx(
            filepath=str(path), check_existing=False, object_types={'MESH'},
            use_mesh_modifiers=False, use_custom_props=False, bake_anim=False,
            use_metadata=False, colors_type="SRGB", path_mode="STRIP",
            apply_scale_options='FBX_SCALE_UNITS', axis_forward='-Z', axis_up='Y',
        )
    if "FINISHED" not in result or path.stat().st_size < 1024:
        raise RuntimeError(f"Export failed: {path.name}")
    if kind == "GLB":
        with path.open('rb') as f:
            magic, version, size, length, chunk = struct.unpack("<4sIII4s", f.read(20))
            if (magic, version, size, chunk) != (b'glTF', 2, path.stat().st_size, b'JSON'):
                raise ValueError("Invalid GLB header")
            data = json.loads(f.read(length))
            primitives = [p for m in data['meshes'] for p in m['primitives']]
            if any("COLOR_0" not in p['attributes'] or "TEXCOORD_0" not in p['attributes'] for p in primitives):
                raise ValueError(f"Missing colors or UVs: {path.name}")
            if data.get('images') or any("uri" in buf for buf in data["buffers"]):
                raise ValueError("Unexpected image or external dependency")


def verify(path, expected):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if path.suffix == ".glb":
        result = bpy.ops.import_scene.gltf(filepath=str(path))
    else:
        result = bpy.ops.import_scene.fbx(filepath=str(path), use_anim=False)
    observed = geometry()
    if "FINISHED" not in result or observed != expected:
        raise ValueError(f"Import mismatch on {path.name}: expected {expected}, got {observed}")


def main():
    args = options()
    parts = json.loads(Path(__file__).with_name("parts.json").read_text(encoding="utf8"))
    kinds = ["GLB", "FBX"] if args.format == "both" else [args.format]
    indices = {}
    for kind in kinds:
        folder = args.output / kind
        folder.mkdir(exist_ok=True, parents=True)
        file = folder / "index.json"
        indices[kind] = json.loads(file.read_text(encoding="utf8")) if file.exists() else {}
    for name in args.only or parts:
        before = time.monotonic()
        if not re.fullmatch(r"[A-Za-z0-9_]+", name) or name not in parts:
            raise ValueError(f"Invalid module {name}")
        jobs = {}
        for kind in kinds:
            path = args.output / kind / (name + "." + kind.lower())
            record = indices[kind].get(name, {})
            if args.resume and path.is_file() and record.get("sha256") == sha256(path):
                if not args.check or record.get("reimported"):
                    continue
            jobs[kind] = path
        if not jobs:
            continue
        print("BEGIN", name, flush=True)
        objects = read_part(args.source, parts[name])
        original = geometry()
        # Blender's glTF exporter validates meshes implicitly. Do this before
        # either exporter so duplicate faces cannot diverge across formats.
        for mesh in {obj.data for obj in objects}:
            if mesh.validate(clean_customdata=False):
                print("Validated", mesh.name)
        metrics = geometry()
        means = prepare_materials(objects)
        for kind, path in jobs.items():
            export(kind, path, means)
        del objects, means
        for kind, path in jobs.items():
            if args.check:
                verify(path, metrics)
            indices[kind][name] = {
                **metrics, "source_triangles": original["triangles"], "file": path.name, "bytes": path.stat().st_size,
                "sha256": sha256(path), "reimported": args.check,
            }
            index = path.parent / "index.json"
            temp = index.with_suffix(".tmp")
            temp.write_text(json.dumps(indices[kind], indent=2, sort_keys=True) + "\n", encoding="utf8")
            temp.replace(index)
        print("DONE", name, metrics, round(time.monotonic()-before, 1), "s", flush=True)


if __name__ == "__main__":
    main()
