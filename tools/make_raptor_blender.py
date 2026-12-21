# Project Cosmic Wings — procedural Raptor starfighter
# Blender 3.6+ / 4.x
#
# Outputs:
#   player_raptor.glb
#   raptor_4view_sheet.png
#   raptor_front_3q.png
#   raptor_top.png
#   raptor_side.png
#   raptor_rear_3q.png
#
# Coordinate convention in Blender:
#   nose +Y, up +Z, right +X; model centred at (0, 0, 0).
#
# The model uses real meshes and layered geometry, not an extrusion card.
# Studio cameras, lights and floor are added only after GLB export.

import bpy
import bmesh
import math
import os
from mathutils import Vector


# ---------------------------------------------------------------------------
# Output / scene setup
# ---------------------------------------------------------------------------

OUTPUT_DIR = os.environ.get(
    "RAPTOR_OUTPUT_DIR",
    os.path.join(os.getcwd(), "raptor_output")
)
os.makedirs(OUTPUT_DIR, exist_ok=True)

# Start with a clean file.
bpy.ops.object.select_all(action="SELECT")
bpy.ops.object.delete(use_global=False)

for datablocks in (
    bpy.data.meshes,
    bpy.data.curves,
    bpy.data.materials,
    bpy.data.cameras,
    bpy.data.lights,
):
    for block in list(datablocks):
        if block.users == 0:
            datablocks.remove(block)

scene = bpy.context.scene
scene.render.film_transparent = False

asset_col = bpy.data.collections.new("Raptor_Asset")
scene.collection.children.link(asset_col)


def link_to_collection(obj, collection):
    """Move an operator-created object into a specific collection."""
    for old_collection in list(obj.users_collection):
        old_collection.objects.unlink(obj)
    collection.objects.link(obj)


# ---------------------------------------------------------------------------
# Palette and PBR materials
# ---------------------------------------------------------------------------

def hex_to_linear(hex_color):
    h = hex_color.strip().lstrip("#")
    rgb = [int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)]
    out = []
    for c in rgb:
        if c <= 0.04045:
            out.append(c / 12.92)
        else:
            out.append(((c + 0.055) / 1.055) ** 2.4)
    return tuple(out)


def set_socket(node, possible_names, value):
    for name in possible_names:
        socket = node.inputs.get(name)
        if socket is not None:
            socket.default_value = value
            return True
    return False


def make_material(
    name,
    color_hex,
    metallic=0.82,
    roughness=0.34,
    alpha=1.0,
    emission_hex=None,
    emission_strength=0.0,
    transmission=0.0,
    coat=0.0,
):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*hex_to_linear(color_hex), alpha)
    mat.use_nodes = True

    nodes = mat.node_tree.nodes
    bsdf = next((n for n in nodes if n.type == "BSDF_PRINCIPLED"), None)
    if bsdf is None:
        bsdf = nodes.new("ShaderNodeBsdfPrincipled")

    set_socket(bsdf, ["Base Color"], (*hex_to_linear(color_hex), alpha))
    set_socket(bsdf, ["Metallic"], metallic)
    set_socket(bsdf, ["Roughness"], roughness)
    set_socket(bsdf, ["Alpha"], alpha)
    set_socket(bsdf, ["Transmission Weight", "Transmission"], transmission)
    set_socket(bsdf, ["Coat Weight", "Clearcoat"], coat)
    set_socket(bsdf, ["Coat Roughness", "Clearcoat Roughness"], 0.12)

    if emission_hex is not None and emission_strength > 0.0:
        emission = (*hex_to_linear(emission_hex), 1.0)
        set_socket(bsdf, ["Emission Color", "Emission"], emission)
        set_socket(bsdf, ["Emission Strength"], emission_strength)

    if alpha < 1.0:
        # Blender 3.x and Blender 4.x use different transparency controls.
        try:
            mat.blend_method = "BLEND"
        except Exception:
            pass
        try:
            mat.surface_render_method = "DITHERED"
        except Exception:
            pass
        try:
            mat.show_transparent_back = True
        except Exception:
            pass

    return mat


MAT = {}

# Painted hull / hard-surface metals.
MAT["hull_top"] = make_material("Armor_Hull_MidSteel_566B82", "#566B82", 0.86, 0.32)
MAT["hull_light"] = make_material("Armor_Hull_LightSteel_91A9C0", "#91A9C0", 0.86, 0.30)
MAT["hull_side"] = make_material("Armor_Hull_ShadowSteel_39495D", "#39495D", 0.88, 0.36)
MAT["deep"] = make_material("Armor_Deep_202936", "#202936", 0.84, 0.39)
MAT["dark_metal"] = make_material("Metal_Dark_101722", "#101722", 0.90, 0.34)
MAT["recess"] = make_material("Recess_Black_080E18", "#080E18", 0.38, 0.48)
MAT["bevel_high"] = make_material("Bevel_Steel_D1E1F0", "#D1E1F0", 0.88, 0.26)
MAT["blue_trim"] = make_material("Blue_Trim_1979B5", "#1979B5", 0.76, 0.29)
MAT["blue_mid"] = make_material("Blue_Armor_42BBEE", "#42BBEE", 0.72, 0.27)
MAT["blue_high"] = make_material("Blue_Armor_96E1FF", "#96E1FF", 0.65, 0.24)

# Canopy facets: metallic 0, glossy, dark blue/cyan, non-emissive.
MAT["glass_dark"] = make_material(
    "Canopy_Glass_Deep_103B60",
    "#103B60",
    metallic=0.0,
    roughness=0.055,
    alpha=0.88,
    transmission=0.10,
    coat=0.28,
)
MAT["glass_blue"] = make_material(
    "Canopy_Glass_Blue_1979B5",
    "#1979B5",
    metallic=0.0,
    roughness=0.045,
    alpha=0.86,
    transmission=0.10,
    coat=0.32,
)
MAT["glass_cyan"] = make_material(
    "Canopy_Glass_Cyan_42BBEE",
    "#42BBEE",
    metallic=0.0,
    roughness=0.04,
    alpha=0.84,
    transmission=0.11,
    coat=0.35,
)
MAT["glass_light"] = make_material(
    "Canopy_Glass_Light_96E1FF",
    "#96E1FF",
    metallic=0.0,
    roughness=0.035,
    alpha=0.82,
    transmission=0.12,
    coat=0.36,
)

# Emission is restricted to the requested ship light locations.
MAT["lamp_cyan"] = make_material(
    "Lamp_Cyan_42BBEE",
    "#42BBEE",
    metallic=0.35,
    roughness=0.23,
    emission_hex="#42BBEE",
    emission_strength=1.25,
)
MAT["lamp_bright"] = make_material(
    "Lamp_Bright_96E1FF",
    "#96E1FF",
    metallic=0.25,
    roughness=0.20,
    emission_hex="#96E1FF",
    emission_strength=1.65,
)
MAT["lamp_deep"] = make_material(
    "Lamp_EngineCore_1979B5",
    "#1979B5",
    metallic=0.40,
    roughness=0.24,
    emission_hex="#1979B5",
    emission_strength=1.05,
)


# ---------------------------------------------------------------------------
# Mesh helpers
# ---------------------------------------------------------------------------

def signed_area(poly):
    area = 0.0
    for i in range(len(poly)):
        x1, y1 = poly[i]
        x2, y2 = poly[(i + 1) % len(poly)]
        area += x1 * y2 - x2 * y1
    return area * 0.5


def ccw(poly):
    pts = list(poly)
    if signed_area(pts) < 0.0:
        pts.reverse()
    return pts


def make_mesh_object(name, verts, faces, materials, face_materials=None, collection=asset_col):
    mesh = bpy.data.meshes.new(name + "_Mesh")
    mesh.from_pydata(verts, [], faces)
    mesh.update()

    for mat in materials:
        if mat is not None:
            mesh.materials.append(mat)

    if face_materials is not None:
        for index, poly in enumerate(mesh.polygons):
            if index < len(face_materials):
                poly.material_index = int(face_materials[index])

    # Recalculate normals on custom ring and shell meshes.
    try:
        bm = bmesh.new()
        bm.from_mesh(mesh)
        bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
        bm.to_mesh(mesh)
        bm.free()
        mesh.update()
    except Exception:
        pass

    obj = bpy.data.objects.new(name, mesh)
    collection.objects.link(obj)
    return obj


def add_bevel(obj, width=0.01, segments=2, material_index=-1):
    if width <= 0:
        return
    mod = obj.modifiers.new("Machined_Chamfer", "BEVEL")
    mod.width = width
    mod.segments = segments
    mod.profile = 0.5
    mod.limit_method = "ANGLE"
    mod.angle_limit = math.radians(28.0)
    try:
        mod.harden_normals = True
    except Exception:
        pass
    try:
        mod.material = material_index
    except Exception:
        pass


def make_prism(
    name,
    polygon_xy,
    z_bottom,
    z_top,
    top_material,
    side_material=None,
    bottom_material=None,
    bevel=0.008,
    segments=2,
    collection=asset_col,
):
    """Bevelled, volume-bearing prism with quad side walls."""
    poly = ccw(polygon_xy)
    n = len(poly)
    if n < 3:
        raise ValueError("A prism polygon needs at least three points.")

    verts = [(x, y, z_bottom) for x, y in poly]
    verts += [(x, y, z_top) for x, y in poly]

    faces = []
    face_mats = []

    # Bottom cap, top cap, then quad side walls.
    faces.append(tuple(reversed(range(n))))
    face_mats.append(1)
    faces.append(tuple(range(n, 2 * n)))
    face_mats.append(0)

    for i in range(n):
        j = (i + 1) % n
        faces.append((i, j, j + n, i + n))
        face_mats.append(2)

    side_material = side_material or top_material
    bottom_material = bottom_material or side_material

    obj = make_mesh_object(
        name,
        verts,
        faces,
        [top_material, bottom_material, side_material],
        face_mats,
        collection,
    )
    if bevel > 0:
        add_bevel(obj, bevel, segments, material_index=2)
    return obj


def rounded_box(
    name,
    center,
    size,
    z_bottom,
    z_top,
    material,
    side_material=None,
    bevel=0.008,
    collection=asset_col,
):
    cx, cy = center
    sx, sy = size
    poly = [
        (cx - sx * 0.5, cy - sy * 0.5),
        (cx + sx * 0.5, cy - sy * 0.5),
        (cx + sx * 0.5, cy + sy * 0.5),
        (cx - sx * 0.5, cy + sy * 0.5),
    ]
    return make_prism(
        name,
        poly,
        z_bottom,
        z_top,
        material,
        side_material or material,
        side_material or material,
        bevel,
        3,
        collection,
    )


def scale_outline(poly, scale):
    cx = sum(p[0] for p in poly) / len(poly)
    cy = sum(p[1] for p in poly) / len(poly)
    return [(cx + (x - cx) * scale, cy + (y - cy) * scale) for x, y in poly]


def ring_prism_xy(
    name,
    outer_poly,
    inner_poly,
    z_bottom,
    z_top,
    top_material,
    side_material,
    inner_material=None,
    bevel=0.004,
):
    """A real raised XY ring with an open centre."""
    outer = ccw(outer_poly)
    inner = ccw(inner_poly)
    if len(outer) != len(inner):
        raise ValueError("XY ring outlines must have matching vertex counts.")
    n = len(outer)

    verts = []
    for z, poly in (
        (z_bottom, outer),
        (z_bottom, inner),
        (z_top, outer),
        (z_top, inner),
    ):
        verts.extend((x, y, z) for x, y in poly)

    ob, ib, ot, it = 0, n, 2 * n, 3 * n
    faces = []
    face_mats = []

    for i in range(n):
        j = (i + 1) % n
        faces.append((ot + i, ot + j, it + j, it + i))
        face_mats.append(0)
        faces.append((ob + j, ob + i, ib + i, ib + j))
        face_mats.append(1)
        faces.append((ob + i, ob + j, ot + j, ot + i))
        face_mats.append(1)
        faces.append((ib + i, it + i, it + j, ib + j))
        face_mats.append(2)

    obj = make_mesh_object(
        name,
        verts,
        faces,
        [top_material, side_material, inner_material or side_material],
        face_mats,
    )
    if bevel > 0:
        add_bevel(obj, bevel, 2, material_index=1)
    return obj


def chamfered_rect_xz(cx, cz, width, height, chamfer):
    x0, x1 = cx - width * 0.5, cx + width * 0.5
    z0, z1 = cz - height * 0.5, cz + height * 0.5
    c = min(chamfer, width * 0.25, height * 0.25)
    return [
        (x0 + c, z0),
        (x1 - c, z0),
        (x1, z0 + c),
        (x1, z1 - c),
        (x1 - c, z1),
        (x0 + c, z1),
        (x0, z1 - c),
        (x0, z0 + c),
    ]


def prism_xz(name, polygon_xz, y_front, y_back, material, side_material=None, bevel=0.002):
    """Polygonal cross-section extruded along the ship's Y axis."""
    poly = ccw(polygon_xz)
    n = len(poly)
    verts = [(x, y_front, z) for x, z in poly]
    verts += [(x, y_back, z) for x, z in poly]

    faces = [tuple(range(n)), tuple(reversed(range(n, 2 * n)))]
    face_mats = [0, 0]
    for i in range(n):
        j = (i + 1) % n
        faces.append((i, j, j + n, i + n))
        face_mats.append(1)

    obj = make_mesh_object(
        name,
        verts,
        faces,
        [material, side_material or material],
        face_mats,
    )
    if bevel > 0:
        add_bevel(obj, bevel, 2, material_index=1)
    return obj


def ring_prism_xz(
    name,
    outer_profile,
    inner_profile,
    y_front,
    y_back,
    lip_material,
    inner_wall_material,
    bevel=0.003,
):
    """Hollow rectangular / octagonal nozzle shell."""
    outer = list(outer_profile)
    inner = list(inner_profile)
    if len(outer) != len(inner):
        raise ValueError("Nozzle ring profiles must have matching vertex counts.")
    n = len(outer)

    verts = []
    verts += [(x, y_front, z) for x, z in outer]
    verts += [(x, y_front, z) for x, z in inner]
    verts += [(x, y_back, z) for x, z in outer]
    verts += [(x, y_back, z) for x, z in inner]

    fo, fi, bo, bi = 0, n, 2 * n, 3 * n
    faces = []
    face_mats = []

    for i in range(n):
        j = (i + 1) % n
        # Front annular lip, rear annular lip, outer wall, hollow throat.
        faces.append((fo + i, fo + j, fi + j, fi + i))
        face_mats.append(0)
        faces.append((bo + i, bi + i, bi + j, bo + j))
        face_mats.append(0)
        faces.append((fo + i, fo + j, bo + j, bo + i))
        face_mats.append(0)
        faces.append((fi + i, bi + i, bi + j, fi + j))
        face_mats.append(1)

    obj = make_mesh_object(
        name,
        verts,
        faces,
        [lip_material, inner_wall_material],
        face_mats,
    )
    if bevel > 0:
        add_bevel(obj, bevel, 2, material_index=0)
    return obj


def add_cylinder(name, location, radius, depth, material, vertices=12, axis=None):
    bpy.ops.mesh.primitive_cylinder_add(
        vertices=vertices,
        radius=radius,
        depth=depth,
        end_fill_type="NGON",
        location=location,
    )
    obj = bpy.context.object
    link_to_collection(obj, asset_col)
    obj.name = name
    if axis is not None:
        direction = Vector(axis).normalized()
        obj.rotation_mode = "QUATERNION"
        obj.rotation_quaternion = direction.to_track_quat("Z", "Y")
    obj.data.materials.append(material)
    return obj


def add_rod(name, start, end, radius, material, vertices=8):
    a = Vector(start)
    b = Vector(end)
    delta = b - a
    if delta.length < 1e-6:
        return None
    obj = add_cylinder(
        name,
        (a + b) * 0.5,
        radius,
        delta.length,
        material,
        vertices,
        delta,
    )
    return obj


def add_surface_line(name, p0, p1, width, z, material, z_thickness=0.002):
    """A fine raised/inset line in the XY surface plane."""
    ax, ay = p0
    bx, by = p1
    dx, dy = bx - ax, by - ay
    length = math.hypot(dx, dy)
    if length < 1e-6:
        return None
    nx, ny = -dy / length * width * 0.5, dx / length * width * 0.5
    poly = [
        (ax + nx, ay + ny),
        (bx + nx, by + ny),
        (bx - nx, by - ny),
        (ax - nx, ay - ny),
    ]
    return make_prism(
        name,
        poly,
        z,
        z + z_thickness,
        material,
        material,
        material,
        bevel=0.0,
    )


# ---------------------------------------------------------------------------
# Component build lists
# ---------------------------------------------------------------------------

hull_parts = []
wing_parts = {-1: [], 1: []}
pod_parts = {-1: [], 1: []}
fin_parts = {-1: [], 1: []}
nozzle_parts = {-1: [], 1: []}
lamp_parts = []
greeble_parts = []


def mirrored(poly, side):
    return [(x * side, y) for x, y in poly]


def append_prism(part_list, name, poly, z0, z1, top, side=None, bottom=None, bevel=0.006):
    obj = make_prism(
        name,
        poly,
        z0,
        z1,
        top,
        side or top,
        bottom or side or top,
        bevel,
        2,
    )
    part_list.append(obj)
    return obj


def add_fastener(x, y, surface_z, radius=0.0075, slot=True):
    """Layered washer and machined screw head; all fasteners join into Greebles."""
    washer = add_cylinder(
        "Greeble_Rivet_Washer",
        (x, y, surface_z + 0.0017),
        radius * 1.55,
        0.0034,
        MAT["dark_metal"],
        vertices=16,
    )
    head = add_cylinder(
        "Greeble_Rivet_Head",
        (x, y, surface_z + 0.0046),
        radius,
        0.0035,
        MAT["bevel_high"],
        vertices=8,
    )
    greeble_parts.extend([washer, head])

    if slot:
        slot_width = radius * 1.15
        slot_length = radius * 1.65
        poly = [
            (x - slot_length * 0.5, y - slot_width * 0.5),
            (x + slot_length * 0.5, y - slot_width * 0.5),
            (x + slot_length * 0.5, y + slot_width * 0.5),
            (x - slot_length * 0.5, y + slot_width * 0.5),
        ]
        slot_obj = make_prism(
            "Greeble_Fastener_Slot",
            poly,
            surface_z + 0.0064,
            surface_z + 0.0072,
            MAT["recess"],
            MAT["recess"],
            MAT["recess"],
            bevel=0.0,
        )
        greeble_parts.append(slot_obj)


# ---------------------------------------------------------------------------
# Main fuselage and layered armor
# ---------------------------------------------------------------------------

hull_outline = [
    (0.000, 1.050),
    (0.045, 0.935),
    (0.075, 0.735),
    (0.120, 0.505),
    (0.165, 0.250),
    (0.190, -0.160),
    (0.215, -0.510),
    (0.205, -0.755),
    (0.155, -0.890),
    (0.000, -0.955),
    (-0.155, -0.890),
    (-0.205, -0.755),
    (-0.215, -0.510),
    (-0.190, -0.160),
    (-0.165, 0.250),
    (-0.120, 0.505),
    (-0.075, 0.735),
    (-0.045, 0.935),
]

hull_parts.append(
    make_prism(
        "Hull_Core",
        hull_outline,
        -0.080,
        0.105,
        MAT["hull_top"],
        MAT["hull_side"],
        MAT["deep"],
        bevel=0.026,
        segments=3,
    )
)

# Lower belly / keel layer. Its edges step below the main top armor.
belly_outline = scale_outline(hull_outline, 0.89)
hull_parts.append(
    make_prism(
        "Hull_Lower_Keel",
        belly_outline,
        -0.135,
        -0.065,
        MAT["deep"],
        MAT["dark_metal"],
        MAT["deep"],
        bevel=0.012,
        segments=2,
    )
)

# Raised central spine base.
spine_poly = [
    (-0.055, 0.925),
    (0.000, 1.005),
    (0.055, 0.925),
    (0.043, 0.755),
    (0.028, 0.645),
    (0.000, 0.605),
    (-0.028, 0.645),
    (-0.043, 0.755),
]
hull_parts.append(
    make_prism(
        "Hull_Nose_Spine",
        spine_poly,
        0.104,
        0.137,
        MAT["hull_light"],
        MAT["hull_side"],
        MAT["hull_top"],
        bevel=0.008,
    )
)

# Two upper needle armor layers / chined nose plates.
for side in (-1, 1):
    nose_plate = [
        (0.012, 0.965),
        (0.041, 0.885),
        (0.062, 0.720),
        (0.040, 0.670),
        (0.010, 0.785),
    ]
    append_prism(
        hull_parts,
        "Hull_Nose_Armor",
        mirrored(nose_plate, side),
        0.128,
        0.151,
        MAT["hull_light"] if side < 0 else MAT["hull_top"],
        MAT["hull_side"],
        MAT["hull_top"],
        bevel=0.004,
    )

# Three stepped chevron plates across the raised spine.
chevrons = [
    (0.645, 0.052, 0.046),
    (0.555, 0.048, 0.041),
    (0.485, 0.038, 0.034),
]
for idx, (cy, half_w, half_h) in enumerate(chevrons):
    poly = [
        (-half_w, cy + half_h),
        (0.0, cy + 0.010),
        (half_w, cy + half_h),
        (half_w * 0.76, cy + half_h + 0.014),
        (0.0, cy + 0.028),
        (-half_w * 0.76, cy + half_h + 0.014),
    ]
    hull_parts.append(
        make_prism(
            "Hull_Spine_Chevron_%02d" % (idx + 1),
            poly,
            0.139,
            0.158 if idx == 0 else 0.153,
            MAT["hull_light"] if idx == 0 else MAT["hull_top"],
            MAT["hull_side"],
            MAT["hull_top"],
            bevel=0.004,
        )
    )

# Paired chined flank armor plates.
flank_poly = [
    (0.073, 0.465),
    (0.112, 0.435),
    (0.151, 0.205),
    (0.157, -0.090),
    (0.141, -0.392),
    (0.113, -0.456),
    (0.103, -0.270),
    (0.113, 0.075),
]
for side in (-1, 1):
    append_prism(
        hull_parts,
        "Hull_Chined_Flank",
        mirrored(flank_poly, side),
        0.090,
        0.132,
        MAT["hull_top"],
        MAT["hull_side"],
        MAT["deep"],
        bevel=0.009,
    )

# Small layered nose cheeks keep the needle faceted without changing its silhouette.
cheek = [
    (0.050, 0.805),
    (0.075, 0.711),
    (0.097, 0.572),
    (0.082, 0.532),
    (0.066, 0.627),
]
for side in (-1, 1):
    append_prism(
        hull_parts,
        "Hull_Nose_Cheek",
        mirrored(cheek, side),
        0.108,
        0.126,
        MAT["hull_top"],
        MAT["hull_side"],
        MAT["deep"],
        bevel=0.003,
    )

# Dark intake wells on both sides of the nose.
for side in (-1, 1):
    intake_poly = [
        (0.073, 0.565),
        (0.096, 0.548),
        (0.106, 0.630),
        (0.096, 0.662),
        (0.078, 0.637),
    ]
    append_prism(
        hull_parts,
        "Hull_Nose_Intake_Recess",
        mirrored(intake_poly, side),
        0.112,
        0.119,
        MAT["recess"],
        MAT["dark_metal"],
        MAT["recess"],
        bevel=0.002,
    )
    intake_inner = [
        (0.079, 0.575),
        (0.092, 0.565),
        (0.098, 0.625),
        (0.091, 0.644),
        (0.082, 0.626),
    ]
    append_prism(
        hull_parts,
        "Hull_Nose_Intake_Inner",
        mirrored(intake_inner, side),
        0.118,
        0.122,
        MAT["dark_metal"],
        MAT["recess"],
        MAT["recess"],
        bevel=0.001,
    )

# Vent-block surrounds and sunken recess plates.
vent_centres = {-1: (-0.112, -0.205), 1: (0.112, -0.205)}
for side in (-1, 1):
    x, y = vent_centres[side]
    append_prism(
        hull_parts,
        "Hull_Vent_Bezel",
        mirrored(
            [
                (0.068, -0.330),
                (0.149, -0.330),
                (0.157, -0.080),
                (0.143, -0.045),
                (0.079, -0.052),
                (0.067, -0.085),
            ],
            side,
        ),
        0.102,
        0.121,
        MAT["dark_metal"],
        MAT["hull_side"],
        MAT["deep"],
        bevel=0.006,
    )
    append_prism(
        hull_parts,
        "Hull_Vent_Recess",
        mirrored(
            [
                (0.079, -0.316),
                (0.140, -0.316),
                (0.145, -0.092),
                (0.137, -0.073),
                (0.082, -0.078),
                (0.076, -0.097),
            ],
            side,
        ),
        0.120,
        0.125,
        MAT["recess"],
        MAT["recess"],
        MAT["recess"],
        bevel=0.0015,
    )

# Rear hull hatch panels: stepped underframes plus raised rounded armor lids.
for side in (-1, 1):
    x = side * 0.102
    rounded_box(
        "Hull_Rear_Hatch_Underframe",
        (x, -0.565),
        (0.151, 0.205),
        0.099,
        0.124,
        MAT["dark_metal"],
        MAT["hull_side"],
        bevel=0.009,
    )
    rounded_box(
        "Hull_Rear_Hatch_Plate",
        (x, -0.565),
        (0.126, 0.174),
        0.121,
        0.151,
        MAT["hull_top"],
        MAT["hull_side"],
        bevel=0.010,
    )
    rounded_box(
        "Hull_Rear_Hatch_Inset",
        (x, -0.565),
        (0.091, 0.127),
        0.150,
        0.153,
        MAT["deep"],
        MAT["deep"],
        bevel=0.006,
    )

# Small angular armor steps around the rear shoulders / exhaust roots.
for side in (-1, 1):
    shoulder_poly = [
        (0.132, -0.398),
        (0.191, -0.432),
        (0.199, -0.695),
        (0.159, -0.773),
        (0.127, -0.702),
        (0.145, -0.552),
    ]
    append_prism(
        hull_parts,
        "Hull_Rear_Shoulder_Armor",
        mirrored(shoulder_poly, side),
        0.067,
        0.112,
        MAT["hull_top"],
        MAT["hull_side"],
        MAT["deep"],
        bevel=0.008,
    )


# ---------------------------------------------------------------------------
# Canopy frame and faceted glass dome
# ---------------------------------------------------------------------------

canopy_outline = [
    (0.000, 0.435),
    (0.051, 0.350),
    (0.078, 0.208),
    (0.084, 0.060),
    (0.067, -0.052),
    (0.000, -0.120),
    (-0.067, -0.052),
    (-0.084, 0.060),
    (-0.078, 0.208),
    (-0.051, 0.350),
]
frame_outer = scale_outline(canopy_outline, 1.19)
frame_inner = scale_outline(canopy_outline, 0.96)

canopy_frame = ring_prism_xy(
    "Canopy_Frame",
    frame_outer,
    frame_inner,
    0.112,
    0.183,
    MAT["dark_metal"],
    MAT["hull_side"],
    MAT["recess"],
    bevel=0.004,
)

# Raised side rails and the front brow of the canopy frame.
for side in (-1, 1):
    rail_poly = [
        (0.048, 0.347),
        (0.068, 0.318),
        (0.089, 0.205),
        (0.093, 0.060),
        (0.076, -0.031),
        (0.064, 0.010),
        (0.076, 0.180),
    ]
    rail = make_prism(
        "Canopy_Frame_Raised_Rail",
        mirrored(rail_poly, side),
        0.177,
        0.201,
        MAT["hull_light"],
        MAT["dark_metal"],
        MAT["hull_side"],
        bevel=0.004,
    )
    # Rails are small additions attached to the canopy frame object via joining below.
    # The object itself remains named Canopy_Frame.
    # Joining is done after the hull groups are complete.
    # A temporary list is stored on the script namespace.
    if "canopy_frame_parts" not in globals():
        canopy_frame_parts = [canopy_frame]
    canopy_frame_parts.append(rail)

brow_poly = [
    (-0.044, 0.360),
    (-0.031, 0.400),
    (0.000, 0.432),
    (0.031, 0.400),
    (0.044, 0.360),
    (0.030, 0.345),
    (0.000, 0.378),
    (-0.030, 0.345),
]
brow = make_prism(
    "Canopy_Frame_Front_Brow",
    brow_poly,
    0.177,
    0.198,
    MAT["bevel_high"],
    MAT["hull_side"],
    MAT["dark_metal"],
    bevel=0.003,
)
canopy_frame_parts.append(brow)

# Faceted almond canopy shell. Rows follow the pointed front-to-aft profile.
canopy_rows = [
    (0.425, 0.012, 0.054),
    (0.340, 0.048, 0.095),
    (0.205, 0.073, 0.112),
    (0.060, 0.078, 0.105),
    (-0.052, 0.061, 0.083),
    (-0.115, 0.010, 0.036),
]
across = [-1.0, -0.5, 0.0, 0.5, 1.0]
glass_verts = []
for y, width, height in canopy_rows:
    for u in across:
        x = width * u
        dome = height * max(0.0, 1.0 - u * u) ** 0.72
        glass_verts.append((x, y, 0.164 + dome))

glass_faces = []
glass_face_mats = []
cols = len(across)
for row in range(len(canopy_rows) - 1):
    for col in range(cols - 1):
        a = row * cols + col
        b = a + 1
        c = (row + 1) * cols + col + 1
        d = (row + 1) * cols + col
        glass_faces.append((a, b, c, d))
        if col == 0 or col == 3:
            glass_face_mats.append(0)
        elif col == 1:
            glass_face_mats.append(2)
        else:
            glass_face_mats.append(1)

# Close the canopy shell at its perimeter so it has real volume.
boundary = []
for j in range(cols):
    boundary.append(0 * cols + j)
for i in range(1, len(canopy_rows)):
    boundary.append(i * cols + (cols - 1))
for j in range(cols - 2, -1, -1):
    boundary.append((len(canopy_rows) - 1) * cols + j)
for i in range(len(canopy_rows) - 2, 0, -1):
    boundary.append(i * cols)

bottom_indices = []
for idx in boundary:
    x, y, _z = glass_verts[idx]
    bottom_indices.append(len(glass_verts))
    glass_verts.append((x, y, 0.151))

for i in range(len(boundary)):
    j = (i + 1) % len(boundary)
    glass_faces.append((boundary[i], boundary[j], bottom_indices[j], bottom_indices[i]))
    glass_face_mats.append(0)

glass_faces.append(tuple(reversed(bottom_indices)))
glass_face_mats.append(0)

canopy_glass = make_mesh_object(
    "Canopy_Glass",
    glass_verts,
    glass_faces,
    [MAT["glass_dark"], MAT["glass_blue"], MAT["glass_cyan"], MAT["glass_light"]],
    glass_face_mats,
)
# Flat facets are intentional; the glossy PBR material supplies the real specular.
for poly in canopy_glass.data.polygons:
    poly.use_smooth = False

# A narrow, non-emissive physical ridge rail across the canopy.
ridge_poly = [
    (-0.0045, 0.385),
    (0.0045, 0.385),
    (0.0055, -0.063),
    (0.0000, -0.091),
    (-0.0055, -0.063),
]
ridge = make_prism(
    "Canopy_Glass_Ridge",
    ridge_poly,
    0.245,
    0.251,
    MAT["blue_high"],
    MAT["blue_trim"],
    MAT["blue_trim"],
    bevel=0.002,
)
# Keep the fine ridge with the Canopy_Glass object.
canopy_glass_parts = [canopy_glass, ridge]


# ---------------------------------------------------------------------------
# Delta wings: volume, edge bevels, recessed panels, flaps and lamps
# ---------------------------------------------------------------------------

wing_outline = [
    (0.115, 0.555),
    (0.205, 0.515),
    (0.395, 0.185),
    (0.965, -0.565),
    (0.995, -0.670),
    (0.950, -0.790),
    (0.805, -0.785),
    (0.535, -0.674),
    (0.310, -0.535),
    (0.155, -0.350),
]

leading_bevel_poly = [
    (0.112, 0.558),
    (0.190, 0.523),
    (0.972, -0.568),
    (0.994, -0.632),
    (0.941, -0.600),
    (0.145, 0.472),
]

leading_strip_poly = [
    (0.193, 0.453),
    (0.228, 0.415),
    (0.913, -0.542),
    (0.885, -0.548),
    (0.171, 0.414),
]

wing_inset_poly = [
    (0.235, 0.348),
    (0.322, 0.270),
    (0.780, -0.434),
    (0.815, -0.568),
    (0.665, -0.566),
    (0.435, -0.452),
    (0.285, -0.270),
]

wing_inner_armor_poly = [
    (0.295, 0.225),
    (0.372, 0.163),
    (0.616, -0.234),
    (0.650, -0.329),
    (0.548, -0.302),
    (0.388, -0.175),
]

flap_poly = [
    (0.522, -0.552),
    (0.693, -0.622),
    (0.827, -0.694),
    (0.900, -0.727),
    (0.867, -0.773),
    (0.785, -0.754),
    (0.638, -0.676),
]

tip_cap_poly = [
    (0.855, -0.590),
    (0.963, -0.605),
    (0.987, -0.673),
    (0.950, -0.760),
    (0.876, -0.754),
    (0.846, -0.693),
]

for side in (-1, 1):
    wing_parts[side].append(
        make_prism(
            "Wing_Base",
            mirrored(wing_outline, side),
            -0.047,
            0.057,
            MAT["hull_top"],
            MAT["hull_side"],
            MAT["deep"],
            bevel=0.022,
            segments=3,
        )
    )
    wing_parts[side].append(
        make_prism(
            "Wing_Leading_Bevel",
            mirrored(leading_bevel_poly, side),
            0.053,
            0.077,
            MAT["bevel_high"],
            MAT["hull_side"],
            MAT["hull_top"],
            bevel=0.005,
        )
    )
    wing_parts[side].append(
        make_prism(
            "Wing_Inset_Panel",
            mirrored(wing_inset_poly, side),
            0.056,
            0.075,
            MAT["deep"],
            MAT["dark_metal"],
            MAT["dark_metal"],
            bevel=0.006,
        )
    )
    wing_parts[side].append(
        make_prism(
            "Wing_Inset_Armor",
            mirrored(wing_inner_armor_poly, side),
            0.074,
            0.087,
            MAT["hull_side"],
            MAT["dark_metal"],
            MAT["deep"],
            bevel=0.004,
        )
    )
    wing_parts[side].append(
        make_prism(
            "Wing_Trailing_Flap",
            mirrored(flap_poly, side),
            0.052,
            0.071,
            MAT["hull_side"],
            MAT["dark_metal"],
            MAT["deep"],
            bevel=0.005,
        )
    )
    wing_parts[side].append(
        make_prism(
            "Wingtip_Armor_Cap",
            mirrored(tip_cap_poly, side),
            0.050,
            0.078,
            MAT["hull_top"],
            MAT["dark_metal"],
            MAT["deep"],
            bevel=0.005,
        )
    )

    # A narrow cyan strip recessed just behind the pale leading-edge bevel.
    lamp_strip = make_prism(
        "Lamp_Wing_Leading_Strip",
        mirrored(leading_strip_poly, side),
        0.073,
        0.078,
        MAT["lamp_cyan"],
        MAT["blue_trim"],
        MAT["blue_trim"],
        bevel=0.0015,
    )
    lamp_parts.append(lamp_strip)

    # A small edge-mounted navigation lamp on each tip.
    nav_poly = [
        (0.913, -0.655),
        (0.948, -0.628),
        (0.977, -0.670),
        (0.952, -0.721),
        (0.920, -0.704),
    ]
    lamp_parts.append(
        make_prism(
            "Lamp_Wingtip_Navigation",
            mirrored(nav_poly, side),
            0.076,
            0.086,
            MAT["lamp_bright"] if side < 0 else MAT["lamp_cyan"],
            MAT["blue_trim"],
            MAT["blue_trim"],
            bevel=0.002,
        )
    )

    # Non-emissive cyan-painted service strip and inset lines on each wing.
    podlike_trim = [
        (0.265, 0.295),
        (0.285, 0.274),
        (0.430, 0.065),
        (0.412, 0.055),
    ]
    wing_parts[side].append(
        make_prism(
            "Wing_Service_Trim",
            mirrored(podlike_trim, side),
            0.076,
            0.081,
            MAT["blue_trim"],
            MAT["dark_metal"],
            MAT["blue_trim"],
            bevel=0.001,
        )
    )

    # Thin dark panel seams; these sit in shallow machined channels.
    seam_specs = [
        ((0.333, 0.230), (0.710, -0.350), 0.006, 0.076),
        ((0.414, -0.405), (0.604, -0.507), 0.006, 0.076),
        ((0.502, -0.119), (0.635, -0.330), 0.005, 0.088),
        ((0.696, -0.596), (0.823, -0.657), 0.005, 0.073),
        ((0.879, -0.724), (0.936, -0.744), 0.004, 0.080),
    ]
    for p0, p1, width, z in seam_specs:
        line = add_surface_line(
            "Wing_Panel_Seam",
            (p0[0] * side, p0[1]),
            (p1[0] * side, p1[1]),
            width,
            z,
            MAT["recess"],
            0.0015,
        )
        if line is not None:
            wing_parts[side].append(line)


# ---------------------------------------------------------------------------
# Outrigger engine pods / nacelles
# ---------------------------------------------------------------------------

pod_outline = [
    (0.455, -0.285),
    (0.565, -0.325),
    (0.695, -0.518),
    (0.806, -0.835),
    (0.818, -0.925),
    (0.758, -0.981),
    (0.650, -0.886),
    (0.525, -0.672),
    (0.438, -0.462),
]

pod_top_poly = [
    (0.507, -0.380),
    (0.586, -0.383),
    (0.704, -0.579),
    (0.780, -0.835),
    (0.747, -0.906),
    (0.681, -0.836),
    (0.568, -0.645),
    (0.491, -0.465),
]

pod_trim_poly = [
    (0.558, -0.428),
    (0.584, -0.440),
    (0.755, -0.829),
    (0.744, -0.866),
    (0.715, -0.840),
]

for side in (-1, 1):
    pod_parts[side].append(
        make_prism(
            "Pod_Nacelle_Body",
            mirrored(pod_outline, side),
            -0.015,
            0.120,
            MAT["hull_side"],
            MAT["deep"],
            MAT["dark_metal"],
            bevel=0.018,
            segments=3,
        )
    )
    pod_parts[side].append(
        make_prism(
            "Pod_Upper_Armor",
            mirrored(pod_top_poly, side),
            0.115,
            0.145,
            MAT["hull_top"],
            MAT["hull_side"],
            MAT["deep"],
            bevel=0.008,
        )
    )
    pod_parts[side].append(
        make_prism(
            "Pod_Cyan_Painted_Trim",
            mirrored(pod_trim_poly, side),
            0.143,
            0.148,
            MAT["blue_trim"],
            MAT["dark_metal"],
            MAT["blue_trim"],
            bevel=0.001,
        )
    )

    # Recessed pod cooling slots, non-emissive.
    for i in range(3):
        cy = -0.595 - i * 0.050
        x = side * (0.635 + i * 0.020)
        greeble_parts.append(
            rounded_box(
                "Pod_Cooling_Recess",
                (x, cy),
                (0.054, 0.018),
                0.142,
                0.147,
                MAT["recess"],
                MAT["dark_metal"],
                bevel=0.002,
            )
        )
        greeble_parts.append(
            rounded_box(
                "Pod_Cooling_Slat",
                (x, cy),
                (0.043, 0.0045),
                0.146,
                0.149,
                MAT["hull_light"],
                MAT["hull_side"],
                bevel=0.001,
            )
        )

    # Raised aft pod end armor.
    pod_parts[side].append(
        make_prism(
            "Pod_Aft_Cap",
            mirrored(
                [
                    (0.696, -0.830),
                    (0.754, -0.873),
                    (0.804, -0.907),
                    (0.790, -0.953),
                    (0.745, -0.975),
                    (0.689, -0.915),
                ],
                side,
            ),
            0.111,
            0.151,
            MAT["hull_side"],
            MAT["dark_metal"],
            MAT["deep"],
            bevel=0.006,
        )
    )


# ---------------------------------------------------------------------------
# Twin swept tail fins
# ---------------------------------------------------------------------------

fin_outline = [
    (0.075, -0.405),
    (0.188, -0.548),
    (0.238, -0.735),
    (0.212, -0.815),
    (0.153, -0.753),
    (0.090, -0.620),
]

fin_cap = [
    (0.111, -0.500),
    (0.174, -0.569),
    (0.216, -0.722),
    (0.182, -0.700),
    (0.128, -0.612),
]

for side in (-1, 1):
    fin_parts[side].append(
        make_prism(
            "Fin_Swept_Base",
            mirrored(fin_outline, side),
            0.035,
            0.245,
            MAT["hull_side"],
            MAT["dark_metal"],
            MAT["deep"],
            bevel=0.012,
            segments=3,
        )
    )
    fin_parts[side].append(
        make_prism(
            "Fin_Armor_Face",
            mirrored(fin_cap, side),
            0.235,
            0.258,
            MAT["hull_top"],
            MAT["hull_side"],
            MAT["deep"],
            bevel=0.004,
        )
    )


# ---------------------------------------------------------------------------
# Hollow, layered twin engine nozzles
# ---------------------------------------------------------------------------

for side in (-1, 1):
    cx = side * 0.103
    cz = 0.002

    outer = chamfered_rect_xz(cx, cz, 0.170, 0.136, 0.027)
    inner = chamfered_rect_xz(cx, cz, 0.112, 0.083, 0.019)

    nozzle_parts[side].append(
        ring_prism_xz(
            "Nozzle_Outer_Hollow_Shell",
            outer,
            inner,
            y_front=-0.765,
            y_back=-1.025,
            lip_material=MAT["hull_side"],
            inner_wall_material=MAT["recess"],
            bevel=0.004,
        )
    )

    inner_outer = chamfered_rect_xz(cx, cz, 0.112, 0.083, 0.019)
    inner_inner = chamfered_rect_xz(cx, cz, 0.087, 0.059, 0.015)
    nozzle_parts[side].append(
        ring_prism_xz(
            "Nozzle_Inner_Machined_Ring",
            inner_outer,
            inner_inner,
            y_front=-0.865,
            y_back=-0.987,
            lip_material=MAT["bevel_high"],
            inner_wall_material=MAT["dark_metal"],
            bevel=0.0025,
        )
    )

    throat_outer = chamfered_rect_xz(cx, cz, 0.087, 0.059, 0.015)
    throat_inner = chamfered_rect_xz(cx, cz, 0.069, 0.043, 0.012)
    nozzle_parts[side].append(
        ring_prism_xz(
            "Nozzle_Deep_Throat_Ring",
            throat_outer,
            throat_inner,
            y_front=-0.922,
            y_back=-0.990,
            lip_material=MAT["dark_metal"],
            inner_wall_material=MAT["recess"],
            bevel=0.0015,
        )
    )

    # Radial turbine vanes sit inside the hollow tunnel, behind the inner lip.
    for blade_index in range(7):
        angle = (2.0 * math.pi * blade_index / 7.0) + math.radians(12.0)
        points = []
        for radius, da in (
            (0.017, -0.17),
            (0.047, 0.12),
            (0.046, 0.34),
            (0.020, 0.28),
        ):
            a = angle + da
            points.append((cx + radius * math.cos(a), cz + radius * math.sin(a)))
        blade = prism_xz(
            "Nozzle_Turbine_Vane",
            points,
            y_front=-0.973,
            y_back=-0.986,
            material=MAT["hull_light"] if blade_index % 3 == 0 else MAT["hull_side"],
            side_material=MAT["dark_metal"],
            bevel=0.001,
        )
        nozzle_parts[side].append(blade)

    # A dark engine diffuser sits behind the glowing core, not across the opening.
    diffuser_poly = chamfered_rect_xz(cx, cz, 0.060, 0.038, 0.010)
    nozzle_parts[side].append(
        prism_xz(
            "Nozzle_Diffuser_Backplate",
            diffuser_poly,
            y_front=-0.958,
            y_back=-0.964,
            material=MAT["dark_metal"],
            side_material=MAT["recess"],
            bevel=0.001,
        )
    )

    # Engine core plates are emissive and are added to Lamps, not painted on the shell.
    core_poly = chamfered_rect_xz(cx, cz, 0.048, 0.029, 0.008)
    lamp_parts.append(
        prism_xz(
            "Lamp_Engine_Core",
            core_poly,
            y_front=-0.967,
            y_back=-0.973,
            material=MAT["lamp_deep"] if side > 0 else MAT["lamp_cyan"],
            side_material=MAT["blue_trim"],
            bevel=0.001,
        )
    )


# ---------------------------------------------------------------------------
# Emissive vent slats and central spine slit
# ---------------------------------------------------------------------------

# Central, narrow, vertical spine slit.
slit_poly = [
    (-0.006, 0.490),
    (0.006, 0.490),
    (0.007, 0.568),
    (0.000, 0.586),
    (-0.007, 0.568),
]
greeble_parts.append(
    make_prism(
        "Spine_Slit_Recess",
        slit_poly,
        0.157,
        0.161,
        MAT["recess"],
        MAT["dark_metal"],
        MAT["recess"],
        bevel=0.001,
    )
)
lamp_parts.append(
    make_prism(
        "Lamp_Central_Spine_Slit",
        [
            (-0.0025, 0.500),
            (0.0025, 0.500),
            (0.003, 0.565),
            (0.000, 0.575),
            (-0.003, 0.565),
        ],
        0.160,
        0.164,
        MAT["lamp_bright"],
        MAT["blue_trim"],
        MAT["blue_trim"],
        bevel=0.0008,
    )
)

# Four short horizontal slats inside each recessed vent block.
for side in (-1, 1):
    cx, cy = vent_centres[side]
    for i in range(4):
        row_y = cy + 0.074 - i * 0.047
        lamp_parts.append(
            rounded_box(
                "Lamp_Vent_Slat",
                (cx, row_y),
                (0.055, 0.008),
                0.125,
                0.130,
                MAT["lamp_cyan"],
                MAT["blue_trim"],
                bevel=0.001,
            )
        )


# ---------------------------------------------------------------------------
# Join mesh groups while preserving component names
# ---------------------------------------------------------------------------

def apply_modifiers(obj):
    if obj is None or obj.type != "MESH":
        return
    if not obj.modifiers:
        return
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    for mod in list(obj.modifiers):
        try:
            bpy.ops.object.modifier_apply(modifier=mod.name)
        except Exception as exc:
            print("Modifier left unapplied:", obj.name, mod.name, exc)
    obj.select_set(False)


def join_meshes(objects, final_name):
    objects = [obj for obj in objects if obj is not None and obj.name in bpy.data.objects]
    if not objects:
        return None

    for obj in objects:
        apply_modifiers(obj)

    bpy.ops.object.select_all(action="DESELECT")
    for obj in objects:
        obj.select_set(True)

    active = objects[0]
    bpy.context.view_layer.objects.active = active
    if len(objects) > 1:
        bpy.ops.object.join()

    active.name = final_name
    active.data.name = final_name + "_Mesh"
    active.select_set(False)
    return active


Hull = join_meshes(hull_parts, "Hull")
Canopy_Frame = join_meshes(canopy_frame_parts, "Canopy_Frame")
Canopy_Glass = join_meshes(canopy_glass_parts, "Canopy_Glass")

Wing_L = join_meshes(wing_parts[-1], "Wing_L")
Wing_R = join_meshes(wing_parts[1], "Wing_R")
Pod_L = join_meshes(pod_parts[-1], "Pod_L")
Pod_R = join_meshes(pod_parts[1], "Pod_R")
Fin_L = join_meshes(fin_parts[-1], "Fin_L")
Fin_R = join_meshes(fin_parts[1], "Fin_R")
Nozzle_L = join_meshes(nozzle_parts[-1], "Nozzle_L")
Nozzle_R = join_meshes(nozzle_parts[1], "Nozzle_R")

# Main component surface fasteners.
for side in (-1, 1):
    # Canopy-frame bolts.
    for x, y in [
        (0.000, 0.401),
        (0.040, 0.337),
        (0.069, 0.219),
        (0.074, 0.073),
        (0.057, -0.035),
    ]:
        add_fastener(side * x, y, 0.185, radius=0.0068)

    # Nose armor and chine plates.
    for x, y, z in [
        (0.035, 0.846, 0.151),
        (0.058, 0.705, 0.128),
        (0.118, 0.344, 0.134),
        (0.145, 0.110, 0.134),
        (0.137, -0.250, 0.134),
    ]:
        add_fastener(side * x, y, z, radius=0.0067)

    # Four points per vent bezel, and four per rear hatch.
    for x, y in [
        (0.076, -0.310),
        (0.148, -0.310),
        (0.076, -0.090),
        (0.145, -0.090),
    ]:
        add_fastener(side * x, y, 0.126, radius=0.0064)

    for x, y in [
        (0.057, -0.638),
        (0.147, -0.638),
        (0.057, -0.493),
        (0.147, -0.493),
    ]:
        add_fastener(side * x, y, 0.153, radius=0.0068)

    # Wing panel fasteners.
    for x, y in [
        (0.315, 0.235),
        (0.405, 0.070),
        (0.514, -0.103),
        (0.627, -0.277),
        (0.720, -0.447),
        (0.758, -0.545),
        (0.433, -0.408),
        (0.579, -0.500),
        (0.713, -0.615),
        (0.845, -0.698),
        (0.270, 0.370),
        (0.855, -0.590),
    ]:
        add_fastener(side * x, y, 0.087, radius=0.0064)

    # Leading-edge reinforcement and wingtip cap fasteners.
    for x, y in [
        (0.205, 0.470),
        (0.335, 0.275),
        (0.478, 0.067),
        (0.633, -0.151),
        (0.779, -0.360),
        (0.902, -0.539),
        (0.912, -0.680),
    ]:
        add_fastener(side * x, y, 0.080, radius=0.0060)

    # Nacelle service plates and hinge rows.
    for x, y in [
        (0.555, -0.381),
        (0.622, -0.480),
        (0.685, -0.578),
        (0.735, -0.681),
        (0.777, -0.801),
        (0.764, -0.917),
    ]:
        add_fastener(side * x, y, 0.152, radius=0.0062)

    # Tail-fin hinge bolts.
    add_fastener(side * 0.104, -0.492, 0.262, radius=0.0058)
    add_fastener(side * 0.176, -0.684, 0.262, radius=0.0058)

# Additional smaller screws on broad armor plates.
extra_screws = [
    (-0.155, 0.330, 0.135), (0.155, 0.330, 0.135),
    (-0.158, -0.165, 0.135), (0.158, -0.165, 0.135),
    (-0.190, -0.515, 0.116), (0.190, -0.515, 0.116),
    (-0.187, -0.695, 0.116), (0.187, -0.695, 0.116),
    (-0.335, 0.160, 0.079), (0.335, 0.160, 0.079),
    (-0.480, -0.300, 0.079), (0.480, -0.300, 0.079),
    (-0.812, -0.700, 0.080), (0.812, -0.700, 0.080),
    (-0.092, 0.790, 0.153), (0.092, 0.790, 0.153),
    (-0.086, 0.585, 0.124), (0.086, 0.585, 0.124),
    (-0.130, -0.830, 0.116), (0.130, -0.830, 0.116),
]
for x, y, z in extra_screws:
    add_fastener(x, y, z, radius=0.0056, slot=False)

# Small screws at the nacelle / wing-root mount points.
for side in (-1, 1):
    for x, y in [
        (0.407, -0.402),
        (0.448, -0.505),
        (0.478, -0.580),
        (0.536, -0.690),
        (0.594, -0.777),
    ]:
        add_fastener(side * x, y, 0.065, radius=0.0053, slot=False)

# Intake and hatch mechanical details, non-emissive.
for side in (-1, 1):
    # Tiny intake lips and step rails.
    greeble_parts.append(
        add_rod(
            "Nose_Intake_Lip",
            (side * 0.078, 0.557, 0.126),
            (side * 0.098, 0.565, 0.126),
            0.0026,
            MAT["hull_light"],
            8,
        )
    )

    # Raised hinge barrels on the hatch plates.
    for y in (-0.624, -0.506):
        greeble_parts.append(
            add_rod(
                "Hatch_Hinge_Pin",
                (side * 0.158, y, 0.137),
                (side * 0.174, y, 0.137),
                0.0042,
                MAT["bevel_high"],
                10,
            )
        )

    # Hydraulic struts from the wing root to the outer mount.
    greeble_parts.append(
        add_rod(
            "Wing_Hydraulic_Strut",
            (side * 0.170, -0.200, 0.100),
            (side * 0.354, -0.405, 0.092),
            0.0060,
            MAT["dark_metal"],
            10,
        )
    )
    greeble_parts.append(
        add_rod(
            "Wing_Hydraulic_Sleeve",
            (side * 0.285, -0.330, 0.096),
            (side * 0.325, -0.375, 0.094),
            0.0090,
            MAT["hull_light"],
            10,
        )
    )

    # Two segmented conduits follow the wing root.
    cable_points_a = [
        (side * 0.145, 0.015, 0.109),
        (side * 0.183, -0.092, 0.114),
        (side * 0.230, -0.195, 0.115),
        (side * 0.312, -0.320, 0.112),
    ]
    cable_points_b = [
        (side * 0.158, 0.005, 0.108),
        (side * 0.202, -0.110, 0.111),
        (side * 0.252, -0.225, 0.110),
        (side * 0.337, -0.350, 0.107),
    ]
    for points, radius, material in (
        (cable_points_a, 0.0038, MAT["dark_metal"]),
        (cable_points_b, 0.0030, MAT["hull_light"]),
    ):
        for i in range(len(points) - 1):
            greeble_parts.append(
                add_rod(
                    "Wing_Root_Cable_Conduit",
                    points[i],
                    points[i + 1],
                    radius,
                    material,
                    8,
                )
            )

    # Cooling fins on the outer nacelle shoulder.
    for i in range(3):
        x = side * (0.665 + i * 0.028)
        greeble_parts.append(
            rounded_box(
                "Pod_Cooling_Fin",
                (x, -0.529 - i * 0.018),
                (0.014, 0.074),
                0.141,
                0.161,
                MAT["hull_side"],
                MAT["dark_metal"],
                bevel=0.002,
            )
        )

    # Small raised sensor pucks on the wing root and nose shoulders.
    greeble_parts.append(
        add_cylinder(
            "Wing_Root_Sensor_Bump",
            (side * 0.205, 0.005, 0.110),
            0.012,
            0.012,
            MAT["hull_light"],
            vertices=12,
        )
    )
    greeble_parts.append(
        add_cylinder(
            "Nose_Sensor_Bump",
            (side * 0.032, 0.845, 0.148),
            0.008,
            0.010,
            MAT["dark_metal"],
            vertices=10,
        )
    )

    # Rear mast / short antenna set.
    greeble_parts.append(
        add_rod(
            "Rear_Antenna_Mast",
            (side * 0.150, -0.735, 0.120),
            (side * 0.170, -0.760, 0.205),
            0.0035,
            MAT["dark_metal"],
            8,
        )
    )
    greeble_parts.append(
        add_rod(
            "Rear_Antenna_Tip",
            (side * 0.170, -0.760, 0.205),
            (side * 0.174, -0.766, 0.226),
            0.0024,
            MAT["hull_light"],
            8,
        )
    )

# A tiny non-emissive pitot probe on the needle nose.
greeble_parts.append(
    add_rod(
        "Nose_Pitot_Probe",
        (0.0, 0.995, 0.112),
        (0.0, 1.082, 0.112),
        0.0030,
        MAT["dark_metal"],
        10,
    )
)
greeble_parts.append(
    add_rod(
        "Nose_Pitot_Base",
        (0.0, 0.963, 0.116),
        (0.0, 1.002, 0.116),
        0.0065,
        MAT["hull_light"],
        10,
    )
)

# Small non-emissive pod and nozzle mounting brackets.
for side in (-1, 1):
    bracket_poly = mirrored(
        [
            (0.145, -0.712),
            (0.214, -0.742),
            (0.285, -0.790),
            (0.272, -0.815),
            (0.185, -0.775),
        ],
        side,
    )
    greeble_parts.append(
        make_prism(
            "Nacelle_Mount_Bracket",
            bracket_poly,
            0.072,
            0.097,
            MAT["dark_metal"],
            MAT["hull_side"],
            MAT["deep"],
            bevel=0.004,
        )
    )
    for x in (0.183, 0.244):
        add_fastener(side * x, -0.766, 0.100, radius=0.0056, slot=False)


# ---------------------------------------------------------------------------
# Fine recessed panel seams / physical armor joints
# ---------------------------------------------------------------------------

for side in (-1, 1):
    # Fuselage chine seams.
    for p0, p1, width, z in [
        ((0.117, 0.355), (0.145, 0.205), 0.0045, 0.134),
        ((0.154, 0.035), (0.150, -0.115), 0.0042, 0.134),
        ((0.145, -0.345), (0.128, -0.420), 0.0040, 0.134),
        ((0.072, 0.711), (0.088, 0.590), 0.0035, 0.128),
    ]:
        line = add_surface_line(
            "Hull_Machined_Panel_Seam",
            (p0[0] * side, p0[1]),
            (p1[0] * side, p1[1]),
            width,
            z,
            MAT["recess"],
            0.0012,
        )
        if line:
            greeble_parts.append(line)

    # Two small raised cable clamps on each wing root.
    for x, y in ((0.245, -0.205), (0.302, -0.302)):
        greeble_parts.append(
            rounded_box(
                "Wing_Root_Cable_Clamp",
                (side * x, y),
                (0.030, 0.018),
                0.112,
                0.123,
                MAT["hull_light"],
                MAT["dark_metal"],
                bevel=0.003,
            )
        )


# ---------------------------------------------------------------------------
# Consolidate exact-name production objects
# ---------------------------------------------------------------------------

Lamps = join_meshes(lamp_parts, "Lamps")
Greebles = join_meshes(greeble_parts, "Greebles")

asset_objects = [
    obj for obj in list(asset_col.objects)
    if obj.type == "MESH"
]

# UV unwrap each named component, then pack components into non-overlapping
# tiles of a shared 4x4 atlas. No baked lighting is placed in base color.
def unwrap_and_pack(objects):
    mesh_objects = [o for o in objects if o.type == "MESH"]
    for obj in mesh_objects:
        if not obj.data.uv_layers:
            obj.data.uv_layers.new(name="UVMap")

        bpy.ops.object.select_all(action="DESELECT")
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        try:
            bpy.ops.object.mode_set(mode="EDIT")
            bpy.ops.mesh.select_all(action="SELECT")
            bpy.ops.uv.smart_project(
                angle_limit=math.radians(66.0),
                island_margin=0.012,
                area_weight=0.0,
                correct_aspect=True,
                scale_to_bounds=False,
            )
            bpy.ops.object.mode_set(mode="OBJECT")
        except Exception as exc:
            try:
                bpy.ops.object.mode_set(mode="OBJECT")
            except Exception:
                pass
            print("Smart UV unwrap warning:", obj.name, exc)

    # Place each component in its own atlas tile. 4x4 supports all named parts.
    tile_size = 0.25
    inset = 0.012
    usable = tile_size - 2.0 * inset
    for index, obj in enumerate(mesh_objects):
        if index >= 16:
            print("Warning: more than 16 mesh objects; extra UVs share the final tile.")
            tile_x, tile_y = 3, 3
        else:
            tile_x = index % 4
            tile_y = index // 4

        uv_layer = obj.data.uv_layers.active
        if uv_layer is None:
            continue

        coords = [loop.uv.copy() for loop in uv_layer.data]
        if not coords:
            continue
        min_u = min(uv.x for uv in coords)
        max_u = max(uv.x for uv in coords)
        min_v = min(uv.y for uv in coords)
        max_v = max(uv.y for uv in coords)
        span_u = max(max_u - min_u, 1e-6)
        span_v = max(max_v - min_v, 1e-6)
        fit_scale = min(usable / span_u, usable / span_v)

        for loop in uv_layer.data:
            u = (loop.uv.x - min_u) * fit_scale
            v = (loop.uv.y - min_v) * fit_scale
            loop.uv.x = tile_x * tile_size + inset + u
            loop.uv.y = tile_y * tile_size + inset + v

    bpy.ops.object.select_all(action="DESELECT")


unwrap_and_pack(asset_objects)

# Triangle budget report after bevels and joining.
triangle_count = 0
for obj in asset_objects:
    for poly in obj.data.polygons:
        triangle_count += max(1, len(poly.vertices) - 2)
print("Raptor mesh triangle estimate:", triangle_count)
if triangle_count < 15000:
    print(
        "Note: bevelled geometry and fasteners are present; "
        "add extra service bolts or nozzle vane detail if a strict 15k minimum is required."
    )
if triangle_count > 35000:
    print("Note: mesh exceeds the requested approximate triangle budget.")

# Make model shading deterministic and keep all model origins at the COM.
for obj in asset_objects:
    obj.location = (0.0, 0.0, 0.0)
    obj.rotation_euler = (0.0, 0.0, 0.0)
    obj.scale = (1.0, 1.0, 1.0)
    obj.data.update()


# ---------------------------------------------------------------------------
# Export the game asset before adding render-only objects
# ---------------------------------------------------------------------------

glb_path = os.path.join(OUTPUT_DIR, "player_raptor.glb")
bpy.ops.object.select_all(action="DESELECT")
for obj in asset_objects:
    obj.select_set(True)
bpy.context.view_layer.objects.active = Hull

try:
    bpy.ops.export_scene.gltf(
        filepath=glb_path,
        export_format="GLB",
        use_selection=True,
        export_apply=True,
        export_texcoords=True,
        export_normals=True,
        export_tangents=True,
        export_materials="EXPORT",
        export_colors=True,
        export_cameras=False,
        export_lights=False,
        export_animations=False,
        export_yup=True,
    )
except TypeError:
    # Compatibility fallback for Blender versions with a changed operator signature.
    bpy.ops.export_scene.gltf(
        filepath=glb_path,
        export_format="GLB",
        use_selection=True,
    )

bpy.ops.object.select_all(action="DESELECT")
print("Exported:", glb_path)


# ---------------------------------------------------------------------------
# Studio render setup (not included in the GLB)
# ---------------------------------------------------------------------------

studio_col = bpy.data.collections.new("Render_Studio_Only")
scene.collection.children.link(studio_col)


def make_studio_material(name, color_hex, roughness=0.8, metallic=0.0):
    return make_material(
        name,
        color_hex,
        metallic=metallic,
        roughness=roughness,
    )


floor_mat = make_studio_material("Studio_Floor_Navy", "#050816", 0.82, 0.08)

bpy.ops.mesh.primitive_plane_add(size=20.0, location=(0.0, 0.0, -0.225))
floor = bpy.context.object
link_to_collection(floor, studio_col)
floor.name = "Studio_Floor"
floor.data.materials.append(floor_mat)


def add_area_light(name, location, target, power, size, color=(1.0, 1.0, 1.0)):
    light_data = bpy.data.lights.new(name, type="AREA")
    light_data.energy = power
    light_data.shape = "DISK"
    light_data.size = size
    light_data.color = color
    light_obj = bpy.data.objects.new(name, light_data)
    studio_col.objects.link(light_obj)
    light_obj.location = location
    direction = Vector(target) - light_obj.location
    light_obj.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
    return light_obj


add_area_light(
    "Studio_Key_Upper_Left",
    (-3.4, 4.0, 5.0),
    (0.0, 0.0, 0.0),
    780.0,
    3.6,
    (0.78, 0.89, 1.0),
)
add_area_light(
    "Studio_Fill_Right",
    (3.5, 1.0, 3.2),
    (0.0, 0.0, 0.0),
    340.0,
    3.2,
    (0.52, 0.72, 1.0),
)
add_area_light(
    "Studio_Rim_Rear",
    (-0.7, -3.5, 3.5),
    (0.0, 0.0, 0.0),
    610.0,
    2.5,
    (0.58, 0.82, 1.0),
)
add_area_light(
    "Studio_Warm_Bounce",
    (2.0, -1.5, 1.7),
    (0.0, 0.0, 0.0),
    125.0,
    2.8,
    (1.0, 0.78, 0.56),
)

world = bpy.data.worlds.new("Raptor_Studio_World") if bpy.data.worlds.get("Raptor_Studio_World") is None else bpy.data.worlds["Raptor_Studio_World"]
scene.world = world
world.use_nodes = True
world.node_tree.nodes["Background"].inputs["Color"].default_value = (*hex_to_linear("#0B1230"), 1.0)
world.node_tree.nodes["Background"].inputs["Strength"].default_value = 0.22


def make_camera(name, location, target, ortho_scale=2.78):
    camera_data = bpy.data.cameras.new(name)
    camera_data.type = "ORTHO"
    camera_data.ortho_scale = ortho_scale
    camera_obj = bpy.data.objects.new(name, camera_data)
    studio_col.objects.link(camera_obj)
    camera_obj.location = location
    direction = Vector(target) - camera_obj.location
    camera_obj.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
    return camera_obj


cameras = {
    "front_3q": make_camera(
        "Camera_Front_ThreeQuarter",
        (3.15, 3.75, 2.95),
        (0.0, 0.0, 0.0),
        2.78,
    ),
    "top": make_camera(
        "Camera_Top",
        (0.0, 0.0, 5.0),
        (0.0, 0.0, 0.0),
        2.72,
    ),
    "side": make_camera(
        "Camera_Side",
        (4.5, -0.20, 0.72),
        (0.0, 0.0, 0.0),
        2.78,
    ),
    "rear_3q": make_camera(
        "Camera_Rear_ThreeQuarter",
        (-3.25, -3.75, 2.80),
        (0.0, 0.0, 0.0),
        2.78,
    ),
}

# Use Cycles for the render sheet if available; it gives the model soft studio shadows.
try:
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 48
    scene.cycles.use_denoising = True
except Exception:
    try:
        scene.render.engine = "BLENDER_EEVEE_NEXT"
    except Exception:
        scene.render.engine = "BLENDER_EEVEE"

scene.render.resolution_x = 900
scene.render.resolution_y = 900
scene.render.resolution_percentage = 100
scene.render.image_settings.file_format = "PNG"
scene.render.image_settings.color_mode = "RGBA"
scene.render.film_transparent = False

try:
    scene.view_settings.view_transform = "AgX"
except Exception:
    pass
try:
    scene.view_settings.look = "AgX - Medium High Contrast"
except Exception:
    pass

view_files = []
view_order = [
    ("front_3q", "raptor_front_3q.png"),
    ("top", "raptor_top.png"),
    ("side", "raptor_side.png"),
    ("rear_3q", "raptor_rear_3q.png"),
]

for camera_key, filename in view_order:
    scene.camera = cameras[camera_key]
    output_path = os.path.join(OUTPUT_DIR, filename)
    scene.render.filepath = output_path
    bpy.ops.render.render(write_still=True)
    view_files.append(output_path)
    print("Rendered:", output_path)


# ---------------------------------------------------------------------------
# Assemble a clean 2x2, text-free render sheet from the four renders
# ---------------------------------------------------------------------------

sheet_scene = bpy.data.scenes.new("Raptor_Render_Sheet")
sheet_world = bpy.data.worlds.new("Raptor_Sheet_World")
sheet_world.use_nodes = True
sheet_world.node_tree.nodes["Background"].inputs["Color"].default_value = (*hex_to_linear("#050816"), 1.0)
sheet_world.node_tree.nodes["Background"].inputs["Strength"].default_value = 1.0
sheet_scene.world = sheet_world

sheet_col = bpy.data.collections.new("Sheet_Images")
sheet_scene.collection.children.link(sheet_col)

sheet_scene.render.engine = "BLENDER_EEVEE_NEXT" if bpy.app.version >= (4, 2, 0) else "BLENDER_EEVEE"
sheet_scene.render.resolution_x = 2048
sheet_scene.render.resolution_y = 2048
sheet_scene.render.resolution_percentage = 100
sheet_scene.render.image_settings.file_format = "PNG"
sheet_scene.render.image_settings.color_mode = "RGBA"
sheet_scene.render.film_transparent = False
try:
    sheet_scene.view_settings.view_transform = "Standard"
except Exception:
    pass
try:
    sheet_scene.view_settings.look = "None"
except Exception:
    pass


def image_emission_material(name, image):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    nt.nodes.clear()

    tex = nt.nodes.new("ShaderNodeTexImage")
    tex.image = image
    tex.interpolation = "Linear"
    tex.extension = "CLIP"

    emission = nt.nodes.new("ShaderNodeEmission")
    emission.inputs["Strength"].default_value = 1.0

    output = nt.nodes.new("ShaderNodeOutputMaterial")
    nt.links.new(tex.outputs["Color"], emission.inputs["Color"])
    nt.links.new(emission.outputs["Emission"], output.inputs["Surface"])
    return mat


def add_sheet_quad(name, center_x, center_y, width, height, material, z=0.02):
    verts = [
        (center_x - width * 0.5, center_y - height * 0.5, z),
        (center_x + width * 0.5, center_y - height * 0.5, z),
        (center_x + width * 0.5, center_y + height * 0.5, z),
        (center_x - width * 0.5, center_y + height * 0.5, z),
    ]
    faces = [(0, 1, 2, 3)]
    mesh = bpy.data.meshes.new(name + "_Mesh")
    mesh.from_pydata(verts, [], faces)
    mesh.update()
    uv_layer = mesh.uv_layers.new(name="UVMap")
    uv_values = [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)]
    for loop in mesh.polygons[0].loop_indices:
        uv_layer.data[loop].uv = uv_values[loop]

    obj = bpy.data.objects.new(name, mesh)
    sheet_col.objects.link(obj)
    obj.data.materials.append(material)
    return obj


# Dark emission-backed sheet field.
bg_mat = bpy.data.materials.new("Sheet_Background")
bg_mat.use_nodes = True
bg_nodes = bg_mat.node_tree.nodes
bg_nodes.clear()
bg_emit = bg_nodes.new("ShaderNodeEmission")
bg_emit.inputs["Color"].default_value = (*hex_to_linear("#050816"), 1.0)
bg_emit.inputs["Strength"].default_value = 1.0
bg_out = bg_nodes.new("ShaderNodeOutputMaterial")
bg_mat.node_tree.links.new(bg_emit.outputs["Emission"], bg_out.inputs["Surface"])
add_sheet_quad("Sheet_Background_Plane", 0.0, 0.0, 4.2, 4.2, bg_mat, z=0.0)

panel_size = 1.94
gap = 0.06
offset = panel_size * 0.5 + gap * 0.5
panel_centers = [
    (-offset, offset),
    (offset, offset),
    (-offset, -offset),
    (offset, -offset),
]

for index, (path, (cx, cy)) in enumerate(zip(view_files, panel_centers)):
    image = bpy.data.images.load(path, check_existing=True)
    try:
        image.colorspace_settings.name = "sRGB"
    except Exception:
        pass
    tex_mat = image_emission_material("Sheet_View_%02d_Material" % (index + 1), image)
    add_sheet_quad(
        "Sheet_View_%02d" % (index + 1),
        cx,
        cy,
        panel_size,
        panel_size,
        tex_mat,
        z=0.025,
    )

sheet_camera_data = bpy.data.cameras.new("Sheet_Orthographic_Camera")
sheet_camera_data.type = "ORTHO"
sheet_camera_data.ortho_scale = 4.15
sheet_camera = bpy.data.objects.new("Sheet_Orthographic_Camera", sheet_camera_data)
sheet_col.objects.link(sheet_camera)
sheet_camera.location = (0.0, 0.0, 5.0)
sheet_camera.rotation_euler = (0.0, 0.0, 0.0)
sheet_scene.camera = sheet_camera

sheet_path = os.path.join(OUTPUT_DIR, "raptor_4view_sheet.png")
sheet_scene.render.filepath = sheet_path
bpy.ops.render.render(write_still=True, scene=sheet_scene.name)
print("Rendered sheet:", sheet_path)
print("Done. GLB and render outputs are in:", OUTPUT_DIR)
