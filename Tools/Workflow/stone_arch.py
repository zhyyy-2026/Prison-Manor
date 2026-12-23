"""Blender example: a freestanding study of the Prison Manor basement arch.

Use Blender in background mode with factory settings. Omit --output to check
geometry without writing a file. All distances are in metres.
"""
import argparse
import math
import sys
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector


def arguments():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--span", type=float, default=1.644, help="between the pier shafts")
    parser.add_argument("--spring", type=float, default=2.102, help="floor to spring line")
    parser.add_argument("--wedges", type=int, default=15, help="odd number including the keystone")
    parser.add_argument("--depth", type=float, default=0.532, help="pier depth")
    parser.add_argument("--output", type=Path, help="new .blend file")
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    a = parser.parse_args(argv)
    if not (1.2 <= a.span <= 4 and 1.9 <= a.spring <= 4 and 0.3 <= a.depth <= 1.2):
        parser.error("Expected span 1.2–4, spring 1.9–4 and depth 0.3–1.2 metres.")
    if not (7 <= a.wedges <= 45 and a.wedges % 2):
        parser.error("Use an odd wedge count from 7 to 45.")
    if a.output:
        a.output = a.output.resolve()
        if a.output.suffix.lower() != ".blend" or a.output.exists():
            parser.error("Choose a new .blend file. Existing files are never replaced.")
    return a


def stone(name, rgb):
    # Self-contained colour variation. The UV layer is available for later tiling.
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*rgb, 1)
    if mat.node_tree is None:
        mat.use_nodes = True
    nodes, links = mat.node_tree.nodes, mat.node_tree.links
    shader = nodes.get("Principled BSDF")
    shader.inputs["Roughness"].default_value = 0.84
    noise = nodes.new("ShaderNodeTexNoise")
    noise.location = (-670, 100)
    noise.inputs["Scale"].default_value = 7
    noise.inputs["Detail"].default_value = 5
    uv = nodes.new("ShaderNodeUVMap")
    uv.location = (-890, 100)
    links.new(uv.outputs["UV"], noise.inputs["Vector"])
    tones = nodes.new("ShaderNodeValToRGB")
    tones.location = (-410, 100)
    for point, scale, at in zip(tones.color_ramp.elements, (0.43, 1.34), (0.27, 0.73)):
        point.position = at
        point.color = (*[c * scale for c in rgb], 1)
    links.new(noise.outputs["Fac"], tones.inputs["Fac"])
    links.new(tones.outputs["Color"], shader.inputs["Base Color"])
    return mat


def prism(name, outline, depth, material, bevel=0.005):
    """Extrude a counterclockwise XZ outline down the Y axis."""
    n = len(outline)
    vertices = [(x, y, z) for y in (-depth / 2, depth / 2) for x, z in outline]
    faces = [list(range(n)), list(reversed(range(n, 2 * n)))]
    for i in range(n):
        j = (i + 1) % n
        faces.append((i, n + i, n + j, j))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    bm = bmesh.new()
    bm.from_mesh(mesh)
    try:
        if (not all(e.is_manifold and e.is_contiguous for e in bm.edges)
                or bm.calc_volume(signed=True) <= 0 or min(f.calc_area() for f in bm.faces) < 1e-8):
            raise ValueError(f"Invalid solid: {name}")
    finally:
        bm.free()

    # Use the two most frontal coordinates for a consistent surface scale.
    uv = mesh.uv_layers.new(name="Stone")
    for poly in mesh.polygons:
        axis = max(range(3), key=lambda i: abs(poly.normal[i]))
        for loop in poly.loop_indices:
            x, y, z = vertices[mesh.loops[loop].vertex_index]
            uv.data[loop].uv = (0.73 * (y if axis == 0 else x), 0.73 * (y if axis == 2 else z))
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    mesh.materials.append(material)
    if bevel:
        mod = obj.modifiers.new("Dressed edge", "BEVEL")
        mod.width, mod.segments = bevel, 2
    return obj


def build(a):
    r, h, n = a.span / 2, a.spring, a.wedges
    ash = stone("Ash", (0.158, 0.155, 0.135))
    slate = stone("Slate", (0.088, 0.09, 0.084))
    lime = stone("Limestone", (0.26, 0.23, 0.17))
    mortar = stone("Mortar", (0.037, 0.033, 0.029))

    def point(radius, angle):
        return radius * math.cos(angle), h + radius * math.sin(angle)

    def opening(radius):
        # Follow the reveals and the intrados continuously, from left to right.
        arc = [point(radius, math.pi * i / n) for i in range(n, -1, -1)]
        return [(-radius, 0), *arc, (radius, 0)]

    # The solid over the doorway must not add a face across the walkable space.
    half, top = r + 1.323, h + r + 0.526
    wall = [(-half, 0), *opening(r + 0.058), (half, 0), (half, top), (-half, top)]
    prism("Spandrel", wall, 0.206, slate, 0)
    bed = opening(r + 0.010) + opening(r + 0.156)[::-1]
    prism("Recessed mortar", bed, a.depth - 0.023, mortar, 0)

    gap = 0.008
    for side, sign in (("Left", -1), ("Right", 1)):
        def block(name, bottom, height, offset, extra_depth, mat):
            x0, x1 = sorted((sign * (r - offset), sign * (r + 0.282 + offset)))
            profile = [(x0, bottom), (x1, bottom), (x1, bottom + height), (x0, bottom + height)]
            prism(f"{side} {name}", profile, a.depth + extra_depth, mat)

        block("base", 0, 0.292, 0.0705, 0.120, ash)
        block("plinth", 0.292, 0.071, 0.043, 0.08, lime)
        pitch = (h - 0.145 - 0.363) / 6
        for i in range(6):
            block(f"course {i+1:02}", 0.363 + i * pitch + gap / 2, pitch - gap,
                  0, 0, ash if i % 2 == 0 else slate)
        block("neck", h - 0.145, 0.085, 0.032, 0.06, ash)
        block("capital", h - 0.06, 0.06, 0.0755, 0.1445, lime)

    # Contract each wedge angle to expose the recessed joints.
    half_gap = gap / (2 * r)
    for i in range(n):
        start = i * math.pi / n + half_gap
        end = (i + 1) * math.pi / n - half_gap
        key = i == n // 2
        shape = [point(r, start), point(r + 0.287, start),
                 point(r + 0.287, end), point(r, end)]
        prism("Keystone" if key else f"Wedge {i+1:02}", shape, a.depth + (0.108 if key else 0.03),
              lime if key else (slate if i % 2 else ash))

    # One camera and two soft lights for inspecting the generated geometry.
    scene = bpy.context.scene
    center = Vector((0, 0, top / 2))
    for name, location, power in (("Warm", (-2, -3, top), 560), ("Rim", (2, 2, top), 340)):
        lamp = bpy.data.lights.new(name, "AREA")
        lamp.energy, lamp.size = power, 3.0
        lamp.color = (1, 0.81, 0.61) if name == "Warm" else (0.66, 0.80, 1)
        light = bpy.data.objects.new(name, lamp)
        scene.collection.objects.link(light)
        light.location = location
        light.rotation_euler = (center - light.location).to_track_quat("-Z", "Y").to_euler()
    camera = bpy.data.objects.new("Elevation", bpy.data.cameras.new("Elevation"))
    scene.collection.objects.link(camera)
    camera.data.type = "ORTHO"
    camera.data.ortho_scale = 1.12 * max(half * 2, top * 1.25)
    camera.location = (0, -8, top / 2)
    camera.rotation_euler.x = math.pi / 2
    scene.camera = camera
    scene.render.resolution_x, scene.render.resolution_y = 1250, 1000
    scene.unit_settings.system = "METRIC"


def check_passage(a):
    scene = bpy.context.scene
    graph = bpy.context.evaluated_depsgraph_get()
    graph.update()

    def blocked(x, z):
        return scene.ray_cast(graph, (x, -2, z), (0, 1, 0), distance=4)[0]

    radius = a.span / 2
    for x in (0, radius - 0.10, -radius + 0.10):
        for z in (0.15, 0.93, 1.7, a.spring - 0.02):
            if blocked(x, z):
                raise ValueError(f"Blocked opening at x={x}, z={z}")
    crown = a.spring + radius * math.cos(math.pi / (2 * a.wedges))
    if blocked(0, crown - 0.03) or not blocked(0, crown + 0.03):
        raise ValueError("Crown height mismatch")
    if not all(blocked(x, 1) for x in (-radius - 0.10, radius + 0.10)):
        raise ValueError("Missing pier")
    print(f"PASS | {a.wedges} wedges | {a.span:.3f} m shaft gap | {crown:.3f} m crown clearance")


if __name__ == "__main__":
    args = arguments()
    if not bpy.app.background or bpy.data.filepath or "--factory-startup" not in sys.argv:
        raise RuntimeError("Start a new background process with --factory-startup and no project.")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    build(args)
    check_passage(args)
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        result = bpy.ops.wm.save_as_mainfile(filepath=str(args.output))
        if "FINISHED" not in result:
            raise RuntimeError("Save failed")
