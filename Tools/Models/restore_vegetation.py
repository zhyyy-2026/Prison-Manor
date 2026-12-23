"""Reconstruct light-weight Geometry Nodes scatter from the creator modules."""
import argparse
import csv
import gzip
import sys
from collections import Counter, defaultdict
from pathlib import Path

import bpy
import numpy as np
from mathutils import Matrix, Quaternion


def place(prototype, rows):
    name = "GN_" + prototype.name.removeprefix("SM_")
    values = np.asarray(rows, dtype=np.float32)
    points = bpy.data.meshes.new(name)
    points.vertices.add(len(values))
    points.vertices.foreach_set("co", values[:, :3].copy().ravel())
    angles = np.array([Quaternion((w, x, y, z)).to_euler() for x, y, z, w in values[:, 3:7]],
                      dtype=np.float32)
    for key, attr in (("Spin", angles), ("Size", values[:, 7:])):
        layer = points.attributes.new(key, 'FLOAT_VECTOR', 'POINT')
        layer.data.foreach_set('vector', attr.copy().ravel())
    points.update()
    host = bpy.data.objects.new(name, points)
    bpy.context.scene.collection.objects.link(host)
    graph = bpy.data.node_groups.new(name, 'GeometryNodeTree')
    graph.interface.new_socket(name='Geometry', in_out='INPUT', socket_type='NodeSocketGeometry')
    graph.interface.new_socket(name='Geometry', in_out='OUTPUT', socket_type='NodeSocketGeometry')
    link = graph.links.new

    def node(kind, x, y):
        item = graph.nodes.new(kind)
        item.location = (x, y)
        return item

    source = node('NodeGroupInput', -460, 210)
    result = node('NodeGroupOutput', 330, 200)
    inst = node('GeometryNodeInstanceOnPoints', 70, 200)
    info = node('GeometryNodeObjectInfo', -460, 0)
    info.inputs['Object'].default_value = prototype
    link(source.outputs['Geometry'], inst.inputs['Points'])
    link(info.outputs['Geometry'], inst.inputs['Instance'])
    for key, y in (("Spin", -240), ("Size", -430)):
        attr = node('GeometryNodeInputNamedAttribute', -460, y)
        attr.data_type = 'FLOAT_VECTOR'
        attr.inputs['Name'].default_value = key
        if key == 'Spin':
            rotation = node('FunctionNodeEulerToRotation', -190, y)
            link(attr.outputs['Attribute'], rotation.inputs['Euler'])
            link(rotation.outputs['Rotation'], inst.inputs['Rotation'])
        else:
            link(attr.outputs['Attribute'], inst.inputs['Scale'])
    link(inst.outputs['Instances'], result.inputs['Geometry'])
    host.modifiers.new(name="Scatter", type='NODES').node_group = graph
    return host.name


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('masters', type=Path)
    parser.add_argument('destination', type=Path)
    args = parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    source, dest = args.masters.resolve(strict=True), args.destination.resolve()
    if not bpy.app.background or bpy.data.filepath or dest.exists() or dest.suffix.lower() != '.blend':
        parser.error('Start in background with an empty session and choose a new .blend output')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if source.suffix.lower() == '.glb':
        bpy.ops.import_scene.gltf(filepath=str(source))
    elif source.suffix.lower() == '.fbx':
        bpy.ops.import_scene.fbx(filepath=str(source), use_anim=False)
    else:
        parser.error('Expected 90_FoliageMasters.glb or 90_FoliageMasters.fbx')
    bpy.context.view_layer.update()
    for obj in bpy.context.scene.objects:
        if obj.type == 'MESH':
            obj.data.transform(obj.matrix_world)
            obj.matrix_world = Matrix.Identity(4)
        obj.hide_render = obj.hide_viewport = True
    rows = defaultdict(list)
    with gzip.open(source.with_name("placements.csv.gz"), "rt", encoding="utf8", newline='') as stream:
        reader = csv.reader(stream)
        next(reader)
        for key, *values in reader:
            rows[key].append(tuple(map(float, values)))
    expected = {place(bpy.data.objects[name], values): len(values) for name, values in rows.items()}
    graph = bpy.context.evaluated_depsgraph_get()
    actual = Counter(item.parent.name for item in graph.object_instances if item.is_instance and item.parent)
    if not expected or actual != expected:
        raise ValueError(f'Instance count check failed. Expected {expected}, got {actual}')
    print("Verified hosts", len(expected), "instances", sum(actual.values()))
    bpy.ops.wm.save_as_mainfile(filepath=str(dest), compress=True)


if __name__ == "__main__":
    main()
