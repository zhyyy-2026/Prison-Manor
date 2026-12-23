"""Extract horizontal cuts through static Blender mesh triangles. No scene edits."""
from pathlib import Path
import sys

import bpy
import numpy as np

CUTS = {"1F": 1.55, "2F": 5.75, "B1": -2.1, "B2": -6.98}


def section(vertices, triangles, z):
    """Intersect triangles with z-plane, taking the upper side of exact hits."""
    above = vertices[:, 2] > z
    found = above[triangles]
    straddles = found.any(axis=1) & ~found.all(axis=1)
    if not straddles.any():
        return
    tri = triangles[straddles]
    flags = found[straddles]
    crosses = flags != np.roll(flags, 1, axis=1)
    p = vertices[tri[crosses]]
    q = vertices[np.roll(tri, 1, axis=1)[crosses]]
    t = (z - p[:, 2]) / (q[:, 2] - p[:, 2])
    lines = (p[:, :2] + t[:, None] * (q[:, :2] - p[:, :2])).reshape(-1, 4)
    return lines


def extract(scene):
    cuts = {}
    for i, obj in enumerate(sorted(scene.objects, key=lambda item: item.name)):
        if obj.type != "MESH" or obj.hide_render:
            continue
        mesh = obj.data
        if not mesh.polygons:
            continue
        transform = np.asarray(obj.matrix_world, dtype=np.float32)
        box = np.asarray(obj.bound_box) @ transform[:3, :3].T + transform[:3, 3]
        low, high = box.min(axis=0), box.max(axis=0)
        if high[0] < -32 or low[0] > 49 or high[1] < -16 or low[1] > 56:
            continue
        heights = [(name, z) for name, z in CUTS.items() if low[2] <= z < high[2]]
        if not heights:
            continue
        v = np.empty(len(mesh.vertices) * 3, dtype=np.float32)
        mesh.vertices.foreach_get("co", v)
        v = v.reshape(-1, 3) @ transform[:3, :3].T + transform[:3, 3]
        mesh.calc_loop_triangles()
        f = np.empty(len(mesh.loop_triangles) * 3, dtype=np.int32)
        mesh.loop_triangles.foreach_get("vertices", f)
        for label, height in heights:
            lines = section(v, f.reshape(-1, 3), height)
            if lines is not None:
                cuts[f"{label}_{i}_{obj.name}"] = lines
    return cuts


if __name__ == "__main__":
    output = Path(sys.argv[sys.argv.index("--") + 1])
    sections = extract(bpy.context.scene)
    if not all(any(k.startswith(level + "_") for k in sections) for level in CUTS):
        raise ValueError("Expected a nonempty section on each of the four levels")
    np.savez_compressed(output, **sections)
    print("Section segments:", sum(len(v) for v in sections.values()))
