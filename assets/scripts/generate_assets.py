#!/usr/bin/env python3
"""
FactoryTower — Reproducible Headless Blender 5.3 3D Asset Pipeline
Style: 2A Alpine Frontier + 2B Canyon Ironworks (Grounded Near-Future Heavy Industrial)

Generates all 12 game-ready glTF 2.0 (.glb) models into:
  /home/fbakkensen/repos/FactoryTower/assets/models/
And renders a lit golden-hour showcase contact sheet into:
  /home/fbakkensen/repos/FactoryTower/design/renders/assets-sheet.png

Usage:
  blender -b --python /home/fbakkensen/repos/FactoryTower/assets/scripts/generate_assets.py
"""

import json
import math
import os
import random
import struct
import sys

import bmesh
import bpy
from mathutils import Euler, Matrix, Vector

REPO_ROOT = "/home/fbakkensen/repos/FactoryTower"
MODELS_DIR = os.path.join(REPO_ROOT, "assets", "models")
RENDERS_DIR = os.path.join(REPO_ROOT, "design", "renders")
CONTACT_SHEET_PATH = os.path.join(RENDERS_DIR, "assets-sheet.png")


# ---------------------------------------------------------------------------
# Color & Material System (Exact Linear sRGB -> Principled BSDF)
# ---------------------------------------------------------------------------

def srgb_to_linear_channel(c: float) -> float:
    if c <= 0.04045:
        return c / 12.92
    return ((c + 0.055) / 1.055) ** 2.4


def hex_to_linear(hex_str: str, alpha: float = 1.0):
    h = hex_str.lstrip("#")
    r = int(h[0:2], 16) / 255.0
    g = int(h[2:4], 16) / 255.0
    b = int(h[4:6], 16) / 255.0
    return (
        srgb_to_linear_channel(r),
        srgb_to_linear_channel(g),
        srgb_to_linear_channel(b),
        alpha,
    )


PALETTE_SPECS = {
    # Core heavy industrial palette
    "gunmetal":      dict(base="#2b3138", metallic=0.78, roughness=0.42),
    "gunmetal_dark": dict(base="#1b2026", metallic=0.72, roughness=0.52),
    "steel":         dict(base="#56616e", metallic=0.85, roughness=0.34),
    "steel_bright":  dict(base="#96a4b3", metallic=0.90, roughness=0.26),
    "ochre":         dict(base="#c98a2c", metallic=0.15, roughness=0.48),
    "slate_teal":    dict(base="#3c6670", metallic=0.25, roughness=0.50),
    "copper":        dict(base="#9e5838", metallic=0.82, roughness=0.38),
    "concrete":      dict(base="#4b5056", metallic=0.05, roughness=0.84),
    # Emissives
    "molten_glow":   dict(base="#ff741a", metallic=0.05, roughness=0.20,
                          emission="#ff5808", emission_strength=6.5),
    "cyan_glow":     dict(base="#28dcff", metallic=0.05, roughness=0.18,
                          emission="#1ec8ff", emission_strength=4.5),
    "amber_trim":    dict(base="#f5a20b", metallic=0.15, roughness=0.30,
                          emission="#f5980b", emission_strength=2.2),
    # Natural / Resource materials
    "pine_dark":     dict(base="#1c3a28", metallic=0.00, roughness=0.88),
    "pine_mid":      dict(base="#264b33", metallic=0.00, roughness=0.86),
    "pine_light":    dict(base="#315c3d", metallic=0.00, roughness=0.84),
    "bark":          dict(base="#3a281d", metallic=0.00, roughness=0.92),
    "bedrock":       dict(base="#3d4045", metallic=0.05, roughness=0.90),
    "ore_mineral":   dict(base="#8c97a3", metallic=0.52, roughness=0.42),
    "iron_ore":      dict(base="#6d7682", metallic=0.58, roughness=0.46),
    "iron_rust":     dict(base="#8d5d3c", metallic=0.42, roughness=0.54),
    "coal":          dict(base="#1e2229", metallic=0.08, roughness=0.68),
}

# Per-material box-projection UV scale (repeats per world meter)
MAT_UV_SCALE = {
    "gunmetal":      0.90,
    "gunmetal_dark": 0.90,
    "steel":         1.05,
    "steel_bright":  1.15,
    "ochre":         0.85,
    "slate_teal":    0.95,
    "copper":        1.10,
    "concrete":      0.80,
    "pine_dark":     1.35,
    "pine_mid":      1.35,
    "pine_light":    1.35,
    "bark":          1.40,
    "bedrock":       0.95,
    "ore_mineral":   1.30,
    "iron_ore":      1.50,
    "iron_rust":     1.50,
    "coal":          1.60,
}


def get_material(name: str) -> bpy.types.Material:
    if name in bpy.data.materials:
        return bpy.data.materials[name]
    spec = PALETTE_SPECS[name]
    mat = bpy.data.materials.new(name=name)
    if mat.node_tree is None:
        mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = hex_to_linear(spec["base"])
    bsdf.inputs["Metallic"].default_value = spec["metallic"]
    bsdf.inputs["Roughness"].default_value = spec["roughness"]
    if "emission" in spec:
        bsdf.inputs["Emission Color"].default_value = hex_to_linear(spec["emission"])
        bsdf.inputs["Emission Strength"].default_value = spec["emission_strength"]
    else:
        bsdf.inputs["Emission Strength"].default_value = 0.0
    return mat


# ---------------------------------------------------------------------------
# BMesh Hard-Surface & Organic Modeling Toolkit
# Note: In Blender Z-up BEFORE glTF Y-up export:
#   +X_bl -> +X_gltf (Forward / East)
#   +Z_bl -> +Y_gltf (Up)
#   -Y_bl -> +Z_gltf (Right / South)
#   +Y_bl -> -Z_gltf (Left / North)
# ---------------------------------------------------------------------------

class ModelBuilder:
    def __init__(self, name: str):
        self.name = name
        self.bm = bmesh.new()
        self.mat_names = []
        self.mat_map = {}

    def mat(self, name: str) -> int:
        if name not in self.mat_map:
            idx = len(self.mat_names)
            self.mat_names.append(name)
            self.mat_map[name] = idx
        return self.mat_map[name]

    def _assign_mat(self, geom_faces, mat_name: str):
        idx = self.mat(mat_name)
        for f in geom_faces:
            f.material_index = idx

    def _merge_sub_bmesh(self, sub_bm: bmesh.types.BMesh, mat_name: str,
                         xform: Matrix = None):
        if xform is not None:
            bmesh.ops.transform(sub_bm, matrix=xform, verts=sub_bm.verts)
        bmesh.ops.recalc_face_normals(sub_bm, faces=sub_bm.faces)
        idx = self.mat(mat_name)
        vert_map = {}
        for v in sub_bm.verts:
            vert_map[v] = self.bm.verts.new(v.co)
        for f in sub_bm.faces:
            try:
                nf = self.bm.faces.new([vert_map[v] for v in f.verts])
                nf.material_index = idx
                nf.smooth = f.smooth
            except ValueError:
                pass
        sub_bm.free()

    def add_box(self, center, size, mat_name: str, bevel: float = 0.014,
                segments: int = 1, rot=(0.0, 0.0, 0.0), smooth: bool = False):
        sx, sy, sz = size
        sub = bmesh.new()
        bmesh.ops.create_cube(sub, size=1.0)
        bmesh.ops.scale(sub, vec=(sx, sy, sz), verts=sub.verts)
        if bevel > 0.0:
            max_b = min(sx, sy, sz) * 0.42
            b = min(bevel, max_b)
            if b > 1e-4:
                bmesh.ops.bevel(
                    sub,
                    geom=list(sub.edges),
                    offset=b,
                    offset_type="OFFSET",
                    segments=segments,
                    profile=0.5,
                    affect="EDGES",
                    clamp_overlap=True,
                )
        for f in sub.faces:
            f.smooth = smooth
        xf = Matrix.Translation(Vector(center)) @ Euler(rot, "XYZ").to_matrix().to_4x4()
        self._merge_sub_bmesh(sub, mat_name, xf)

    def add_tapered_box(self, center, bottom_xy, top_xy, height, mat_name: str,
                        top_offset_xy=(0.0, 0.0), bevel: float = 0.014,
                        segments: int = 1, rot=(0.0, 0.0, 0.0), smooth: bool = False):
        """Creates a chamfered/tapered frustum box centered at `center` (Z center)."""
        bx, by = bottom_xy[0] * 0.5, bottom_xy[1] * 0.5
        tx, ty = top_xy[0] * 0.5, top_xy[1] * 0.5
        ox, oy = top_offset_xy
        hz = height * 0.5
        sub = bmesh.new()
        v0 = sub.verts.new((-bx, -by, -hz))
        v1 = sub.verts.new((bx, -by, -hz))
        v2 = sub.verts.new((bx, by, -hz))
        v3 = sub.verts.new((-bx, by, -hz))
        v4 = sub.verts.new((-tx + ox, -ty + oy, hz))
        v5 = sub.verts.new((tx + ox, -ty + oy, hz))
        v6 = sub.verts.new((tx + ox, ty + oy, hz))
        v7 = sub.verts.new((-tx + ox, ty + oy, hz))
        sub.faces.new((v3, v2, v1, v0))  # bottom
        sub.faces.new((v4, v5, v6, v7))  # top
        sub.faces.new((v0, v1, v5, v4))
        sub.faces.new((v1, v2, v6, v5))
        sub.faces.new((v2, v3, v7, v6))
        sub.faces.new((v3, v0, v4, v7))
        bmesh.ops.recalc_face_normals(sub, faces=sub.faces)
        if bevel > 0.0:
            b = min(bevel, min(bottom_xy[0], bottom_xy[1], top_xy[0], top_xy[1], height) * 0.35)
            if b > 1e-4:
                bmesh.ops.bevel(
                    sub,
                    geom=list(sub.edges),
                    offset=b,
                    offset_type="OFFSET",
                    segments=segments,
                    profile=0.5,
                    affect="EDGES",
                    clamp_overlap=True,
                )
        for f in sub.faces:
            f.smooth = smooth
        xf = Matrix.Translation(Vector(center)) @ Euler(rot, "XYZ").to_matrix().to_4x4()
        self._merge_sub_bmesh(sub, mat_name, xf)

    def add_cylinder(self, center, r_bottom, r_top, height, segs: int,
                     mat_name: str, bevel: float = 0.008, rot=(0.0, 0.0, 0.0),
                     smooth: bool = True, cap_ends: bool = True):
        sub = bmesh.new()
        bmesh.ops.create_cone(
            sub,
            cap_ends=cap_ends,
            cap_tris=False,
            segments=segs,
            radius1=r_bottom,
            radius2=r_top,
            depth=height,
        )
        bmesh.ops.recalc_face_normals(sub, faces=sub.faces)
        if bevel > 0.0 and cap_ends and r_bottom > 0.005 and r_top > 0.005:
            cap_edges = [e for e in sub.edges if abs(e.verts[0].co.z - e.verts[1].co.z) < 1e-4]
            b = min(bevel, min(r_bottom, r_top) * 0.4, height * 0.35)
            if b > 1e-4 and cap_edges:
                bmesh.ops.bevel(
                    sub,
                    geom=cap_edges,
                    offset=b,
                    offset_type="OFFSET",
                    segments=1,
                    profile=0.5,
                    affect="EDGES",
                    clamp_overlap=True,
                )
        for f in sub.faces:
            f.smooth = smooth
        xf = Matrix.Translation(Vector(center)) @ Euler(rot, "XYZ").to_matrix().to_4x4()
        self._merge_sub_bmesh(sub, mat_name, xf)

    def add_hollow_tube(self, center, r_outer, r_inner, height, segs: int,
                        mat_name: str, rot=(0.0, 0.0, 0.0), smooth: bool = True):
        """Creates a thick-walled open cylindrical tube (great for smokestack rims, collars, reactor rings)."""
        sub = bmesh.new()
        hz = height * 0.5
        rings = []
        for (rad, z) in [(r_outer, -hz), (r_outer, hz), (r_inner, hz), (r_inner, -hz)]:
            ring = []
            for i in range(segs):
                a = 2.0 * math.pi * i / segs
                ring.append(sub.verts.new((rad * math.cos(a), rad * math.sin(a), z)))
            rings.append(ring)
        for r_idx in range(4):
            rA = rings[r_idx]
            rB = rings[(r_idx + 1) % 4]
            for i in range(segs):
                ni = (i + 1) % segs
                sub.faces.new((rA[i], rA[ni], rB[ni], rB[i]))
        bmesh.ops.recalc_face_normals(sub, faces=sub.faces)
        for f in sub.faces:
            f.smooth = smooth
        xf = Matrix.Translation(Vector(center)) @ Euler(rot, "XYZ").to_matrix().to_4x4()
        self._merge_sub_bmesh(sub, mat_name, xf)

    def add_strut(self, p0, p1, width: float, thickness: float, mat_name: str,
                  bevel: float = 0.005):
        """Creates an oriented steel beam from p0 to p1."""
        v0, v1 = Vector(p0), Vector(p1)
        diff = v1 - v0
        length = diff.length
        if length < 1e-5:
            return
        mid = (v0 + v1) * 0.5
        direction = diff.normalized()
        up_ref = Vector((0.0, 0.0, 1.0))
        if abs(direction.dot(up_ref)) > 0.98:
            up_ref = Vector((1.0, 0.0, 0.0))
        side = direction.cross(up_ref).normalized()
        ortho_up = side.cross(direction).normalized()
        rot_mat = Matrix((
            (direction.x, side.x, ortho_up.x, 0.0),
            (direction.y, side.y, ortho_up.y, 0.0),
            (direction.z, side.z, ortho_up.z, 0.0),
            (0.0, 0.0, 0.0, 1.0),
        ))
        sub = bmesh.new()
        bmesh.ops.create_cube(sub, size=1.0)
        bmesh.ops.scale(sub, vec=(length, width, thickness), verts=sub.verts)
        if bevel > 0.0:
            b = min(bevel, min(width, thickness) * 0.35)
            if b > 1e-4:
                bmesh.ops.bevel(
                    sub,
                    geom=list(sub.edges),
                    offset=b,
                    offset_type="OFFSET",
                    segments=1,
                    profile=0.5,
                    affect="EDGES",
                    clamp_overlap=True,
                )
        for f in sub.faces:
            f.smooth = False
        xf = Matrix.Translation(mid) @ rot_mat
        self._merge_sub_bmesh(sub, mat_name, xf)

    def add_pipe_path(self, points, radius: float, segs: int, mat_name: str,
                      corner_subdiv: int = 2, cap_ends: bool = True):
        """Sweeps a smooth rounded industrial pipe along a 3D polyline."""
        pts = [Vector(p) for p in points]
        # Round sharp corners using quadratic fillet points
        if corner_subdiv > 0 and len(pts) >= 3:
            smoothed = [pts[0]]
            for i in range(1, len(pts) - 1):
                p_prev, p_curr, p_next = pts[i - 1], pts[i], pts[i + 1]
                v_in = p_curr - p_prev
                v_out = p_next - p_curr
                r_fillet = min(radius * 2.0, v_in.length * 0.38, v_out.length * 0.38)
                a = p_curr - v_in.normalized() * r_fillet
                b = p_curr + v_out.normalized() * r_fillet
                for k in range(corner_subdiv + 2):
                    t = k / float(corner_subdiv + 1)
                    q = ((1 - t) ** 2) * a + 2 * (1 - t) * t * p_curr + (t ** 2) * b
                    smoothed.append(q)
            smoothed.append(pts[-1])
            pts = smoothed

        sub = bmesh.new()
        rings = []
        prev_u = None
        for i, p in enumerate(pts):
            if i == 0:
                tangent = (pts[1] - pts[0]).normalized()
            elif i == len(pts) - 1:
                tangent = (pts[-1] - pts[-2]).normalized()
            else:
                t1 = (pts[i] - pts[i - 1]).normalized()
                t2 = (pts[i + 1] - pts[i]).normalized()
                tangent = (t1 + t2)
                tangent = tangent.normalized() if tangent.length > 1e-5 else t1

            if prev_u is None:
                ref = Vector((0, 0, 1)) if abs(tangent.z) < 0.9 else Vector((1, 0, 0))
                u = tangent.cross(ref).normalized()
            else:
                u = prev_u - tangent * prev_u.dot(tangent)
                if u.length < 1e-5:
                    ref = Vector((0, 0, 1)) if abs(tangent.z) < 0.9 else Vector((1, 0, 0))
                    u = tangent.cross(ref).normalized()
                else:
                    u.normalize()
            v = tangent.cross(u).normalized()
            prev_u = u

            ring = []
            for s in range(segs):
                ang = 2.0 * math.pi * s / segs
                offset = (u * math.cos(ang) + v * math.sin(ang)) * radius
                ring.append(sub.verts.new(p + offset))
            rings.append(ring)

        for i in range(len(rings) - 1):
            r0, r1 = rings[i], rings[i + 1]
            for s in range(segs):
                ns = (s + 1) % segs
                sub.faces.new((r0[s], r0[ns], r1[ns], r1[s]))
        if cap_ends:
            sub.faces.new(list(reversed(rings[0])))
            sub.faces.new(rings[-1])
        bmesh.ops.recalc_face_normals(sub, faces=sub.faces)
        for f in sub.faces:
            f.smooth = True
        self._merge_sub_bmesh(sub, mat_name)

    def add_faceted_rock(self, center, radii, seed: int, mat_name: str,
                         subdivisions: int = 1, clip_z_min: float = None,
                         rot=(0.0, 0.0, 0.0), jitter: float = 0.24):
        """Creates an angular faceted mineral rock / ore nugget."""
        rng = random.Random(seed)
        sub = bmesh.new()
        bmesh.ops.create_icosphere(sub, subdivisions=subdivisions, radius=1.0)
        rx, ry, rz = radii
        for v in sub.verts:
            d = v.co.normalized()
            scale_n = 1.0 + rng.uniform(-jitter, jitter)
            # Sharpen upper peaks slightly for crystalline angularity
            if d.z > 0.2:
                scale_n *= 1.0 + 0.14 * d.z
            v.co = Vector((d.x * rx * scale_n, d.y * ry * scale_n, d.z * rz * scale_n))
        xf = Matrix.Translation(Vector(center)) @ Euler(rot, "XYZ").to_matrix().to_4x4()
        bmesh.ops.transform(sub, matrix=xf, verts=sub.verts)
        if clip_z_min is not None:
            for v in sub.verts:
                if v.co.z < clip_z_min:
                    v.co.z = clip_z_min
        bmesh.ops.recalc_face_normals(sub, faces=sub.faces)
        for f in sub.faces:
            f.smooth = False
        self._merge_sub_bmesh(sub, mat_name)

    def add_pine_bough_tier(self, z_base: float, height: float, r_outer: float,
                            r_inner: float, lobes: int, seed: int,
                            mat_name: str, rot_offset: float = 0.0,
                            droop: float = 0.07):
        """Creates a sculpted, jagged alpine conifer bough tier with drooping branch tips."""
        rng = random.Random(seed)
        sub = bmesh.new()
        n_ring = lobes * 2
        bottom_ring = []
        mid_ring = []
        z_mid = z_base + height * 0.44
        z_top = z_base + height

        tilt_x = rng.uniform(-0.025, 0.025)
        tilt_y = rng.uniform(-0.025, 0.025)

        for i in range(n_ring):
            ang = rot_offset + (2.0 * math.pi * i / n_ring) + rng.uniform(-0.04, 0.04)
            is_tip = (i % 2 == 0)
            rad = (r_outer if is_tip else r_inner) * rng.uniform(0.92, 1.08)
            zb = z_base - (droop if is_tip else -droop * 0.35) + rng.uniform(-0.015, 0.015)
            bx = rad * math.cos(ang)
            by = rad * math.sin(ang)
            bottom_ring.append(sub.verts.new((bx, by, zb + tilt_x * bx + tilt_y * by)))

            rad_m = rad * (0.58 if is_tip else 0.66)
            zm = z_mid + rng.uniform(-0.012, 0.015)
            mx = rad_m * math.cos(ang)
            my = rad_m * math.sin(ang)
            mid_ring.append(sub.verts.new((mx, my, zm)))

        v_apex = sub.verts.new((tilt_x * 0.4, tilt_y * 0.4, z_top))
        v_under = sub.verts.new((0.0, 0.0, z_base + 0.05))

        for i in range(n_ring):
            ni = (i + 1) % n_ring
            # Lower skirt face
            sub.faces.new((bottom_ring[i], bottom_ring[ni], mid_ring[ni], mid_ring[i]))
            # Upper crown face
            sub.faces.new((mid_ring[i], mid_ring[ni], v_apex))
            # Underside closing face
            sub.faces.new((bottom_ring[ni], bottom_ring[i], v_under))

        bmesh.ops.recalc_face_normals(sub, faces=sub.faces)
        for f in sub.faces:
            f.smooth = False
        self._merge_sub_bmesh(sub, mat_name)

    def build_object(self, ground_z: float = 0.0, sharp_angle_deg: float = 36.0) -> bpy.types.Object:
        """Finalizes the BMesh into a cleanly grounded, sharp-creased Blender Object."""
        if ground_z is not None and len(self.bm.verts) > 0:
            min_z = min(v.co.z for v in self.bm.verts)
            dz = ground_z - min_z
            if abs(dz) > 1e-6:
                for v in self.bm.verts:
                    v.co.z += dz

        bmesh.ops.recalc_face_normals(self.bm, faces=self.bm.faces)

        # Clean box-projected TEXCOORD_0 UVs per face for real PBR texture & normal mapping
        uv_layer = self.bm.loops.layers.uv.verify()
        for f in self.bm.faces:
            mname = self.mat_names[f.material_index] if f.material_index < len(self.mat_names) else ""
            sc = MAT_UV_SCALE.get(mname, 1.0)
            n = f.normal
            ax, ay, az = abs(n.x), abs(n.y), abs(n.z)
            for loop in f.loops:
                co = loop.vert.co
                if az >= ax and az >= ay:
                    u, v = co.x * sc, co.y * sc
                elif ax >= ay and ax >= az:
                    u, v = co.y * sc, co.z * sc
                else:
                    u, v = co.x * sc, co.z * sc
                loop[uv_layer].uv = (u, v)

        # Mark crisp hard-surface creases while keeping cylinders/pipes smooth
        thresh = math.radians(sharp_angle_deg)
        for e in self.bm.edges:
            if len(e.link_faces) == 2:
                f0, f1 = e.link_faces
                if not f0.smooth and not f1.smooth:
                    e.smooth = False
                else:
                    ang = e.calc_face_angle(0.0)
                    e.smooth = (ang <= thresh)
            else:
                e.smooth = False

        mesh = bpy.data.meshes.new(self.name)
        self.bm.to_mesh(mesh)
        self.bm.free()

        for mname in self.mat_names:
            mesh.materials.append(get_material(mname))

        obj = bpy.data.objects.new(self.name, mesh)
        bpy.context.collection.objects.link(obj)
        obj.location = (0.0, 0.0, 0.0)
        obj.rotation_euler = (0.0, 0.0, 0.0)
        obj.scale = (1.0, 1.0, 1.0)
        return obj


# ---------------------------------------------------------------------------
# 1. core.glb — Fortified Octagonal Central Core (1.45 x 1.45, H=1.55)
# ---------------------------------------------------------------------------

def build_core() -> bpy.types.Object:
    b = ModelBuilder("core")

    # Tiered octagonal armored plinth (~1.45 x 1.45, rotated pi/8 so flats align with N/E/S/W)
    b.add_cylinder((0, 0, 0.095), 0.78, 0.74, 0.19, 8, "gunmetal",
                   bevel=0.016, rot=(0, 0, math.pi / 8), smooth=False)
    b.add_cylinder((0, 0, 0.25), 0.67, 0.62, 0.15, 8, "gunmetal_dark",
                   bevel=0.012, rot=(0, 0, math.pi / 8), smooth=False)
    b.add_cylinder((0, 0, 0.345), 0.60, 0.58, 0.05, 8, "steel",
                   bevel=0.0, rot=(0, 0, math.pi / 8), smooth=False)

    # Central glowing cyan reactor cylinder + 3 armored containment rings
    b.add_cylinder((0, 0, 0.65), 0.37, 0.37, 0.58, 12, "cyan_glow",
                   bevel=0.0, smooth=True)
    for rz in (0.43, 0.65, 0.87):
        b.add_hollow_tube((0, 0, rz), 0.43, 0.375, 0.045, 12, "gunmetal", smooth=True)

    # 4 Angled Corner Buttresses at 45, 135, 225, 315 deg
    for k in range(4):
        ang = math.radians(45 + 90 * k)
        ca, sa = math.cos(ang), math.sin(ang)
        # Main heavy sloped buttress body
        b.add_tapered_box(
            (ca * 0.56, sa * 0.56, 0.45),
            bottom_xy=(0.36, 0.28),
            top_xy=(0.20, 0.22),
            height=0.86,
            mat_name="gunmetal",
            top_offset_xy=(-0.10, 0.0),
            bevel=0.014,
            rot=(0, 0, ang),
        )
        # Ochre armor shoulder shield on outer sloped face
        b.add_tapered_box(
            (ca * 0.60, sa * 0.60, 0.46),
            bottom_xy=(0.18, 0.22),
            top_xy=(0.11, 0.17),
            height=0.58,
            mat_name="ochre",
            top_offset_xy=(-0.08, 0.0),
            bevel=0.012,
            rot=(0, 0, ang),
        )
        # Slate-teal upper buttress knee cap
        b.add_box(
            (ca * 0.47, sa * 0.47, 0.86),
            (0.22, 0.24, 0.14),
            "slate_teal",
            bevel=0.012,
            rot=(0, 0, ang),
        )
        # Subtle warm amber corner beacon strip
        b.add_box(
            (ca * 0.67, sa * 0.67, 0.24),
            (0.04, 0.15, 0.032),
            "amber_trim",
            bevel=0.0,
            rot=(0, 0, ang),
        )

    # 4 Cardinal Cooling Radiator Fin Banks + Copper Power Conduits (+X, -X, +Y, -Y)
    for k in range(4):
        ang = math.radians(90 * k)
        ca, sa = math.cos(ang), math.sin(ang)
        tx, ty = -sa, ca
        # 4 brushed steel vertical cooling fins per cardinal bay (clean silhouette, low tris)
        for fi in (-1.5, -0.5, 0.5, 1.5):
            off = fi * 0.082
            b.add_box(
                (ca * 0.50 + tx * off, sa * 0.50 + ty * off, 0.60),
                (0.085, 0.024, 0.38),
                "steel",
                bevel=0.0,
                rot=(0, 0, ang),
            )
        # Curved oxidized copper power conduit arching from plinth into upper collar
        p_base = Vector((ca * 0.64 + tx * 0.17, sa * 0.64 + ty * 0.17, 0.20))
        p_mid1 = Vector((ca * 0.64 + tx * 0.17, sa * 0.64 + ty * 0.17, 0.72))
        p_mid2 = Vector((ca * 0.50 + tx * 0.13, sa * 0.50 + ty * 0.13, 0.96))
        p_top = Vector((ca * 0.38 + tx * 0.08, sa * 0.38 + ty * 0.08, 0.98))
        b.add_pipe_path([p_base, p_mid1, p_mid2, p_top], 0.028, 6, "copper", corner_subdiv=1)
        b.add_cylinder((p_base.x, p_base.y, 0.21), 0.046, 0.046, 0.04, 6, "gunmetal", bevel=0.0)

    # Upper Armored Crown Collar
    b.add_cylinder((0, 0, 0.97), 0.53, 0.49, 0.14, 8, "slate_teal",
                   bevel=0.012, rot=(0, 0, math.pi / 8), smooth=False)
    b.add_cylinder((0, 0, 1.07), 0.46, 0.42, 0.09, 8, "ochre",
                   bevel=0.010, rot=(0, 0, math.pi / 8), smooth=False)

    # Glowing Top Cyan Reactor Ring + Protective Steel Rim
    b.add_hollow_tube((0, 0, 1.135), 0.36, 0.26, 0.055, 12, "cyan_glow", smooth=True)
    b.add_hollow_tube((0, 0, 1.125), 0.40, 0.36, 0.045, 12, "steel", smooth=True)
    b.add_cylinder((0, 0, 1.15), 0.25, 0.19, 0.09, 10, "gunmetal", bevel=0.010, smooth=True)

    # Central Comms / Tesla Spire up to H=1.55
    b.add_cylinder((0, 0, 1.33), 0.068, 0.032, 0.32, 8, "steel", bevel=0.0, smooth=True)
    for (rz, r_ring) in [(1.25, 0.145), (1.33, 0.118), (1.41, 0.090)]:
        b.add_hollow_tube((0, 0, rz), r_ring, r_ring - 0.028, 0.024, 10, "steel_bright", smooth=True)
        b.add_cylinder((0, 0, rz), r_ring - 0.024, r_ring - 0.024, 0.014, 10, "copper", bevel=0.0, smooth=True)
    # Glowing cyan finial beacon tip at H=1.55
    b.add_cylinder((0, 0, 1.505), 0.044, 0.024, 0.09, 8, "cyan_glow", bevel=0.004, smooth=True)

    return b.build_object(ground_z=0.0)


# ---------------------------------------------------------------------------
# 2. miner.glb — Chunky Ore Miner (1.12 x 1.12, H=1.25, +X chute)
# ---------------------------------------------------------------------------

def build_miner() -> bpy.types.Object:
    b = ModelBuilder("miner")

    # 4 Heavy Gunmetal Stabilizer Feet & Splayed Legs grounded at Z=0
    leg_coords = [(-0.44, -0.44), (-0.44, 0.44), (0.40, -0.44), (0.40, 0.44)]
    for (lx, ly) in leg_coords:
        b.add_box((lx, ly, 0.045), (0.22, 0.22, 0.09), "gunmetal", bevel=0.012)
        b.add_box((lx, ly, 0.095), (0.15, 0.15, 0.028), "steel", bevel=0.0)
        ix, iy = lx * 0.72, ly * 0.72
        b.add_strut((lx, ly, 0.08), (ix, iy, 0.34), 0.11, 0.11, "gunmetal", bevel=0.008)

    # Heavy Chamfered Gunmetal Chassis Deck (open center for visible auger drill!)
    b.add_box((-0.27, 0.0, 0.34), (0.44, 0.84, 0.12), "gunmetal", bevel=0.012)
    b.add_box((0.24, -0.34, 0.34), (0.44, 0.16, 0.12), "gunmetal", bevel=0.010)
    b.add_box((0.24, 0.34, 0.34), (0.44, 0.16, 0.12), "gunmetal", bevel=0.010)
    b.add_box((0.37, 0.0, 0.34), (0.16, 0.56, 0.12), "gunmetal", bevel=0.010)

    # Armored drill collar ring around auger bore (centered at X=0.08, Y=0)
    dx = 0.08
    b.add_hollow_tube((dx, 0.0, 0.34), 0.23, 0.15, 0.11, 10, "gunmetal_dark", smooth=True)
    b.add_hollow_tube((dx, 0.0, 0.40), 0.20, 0.145, 0.04, 10, "steel_bright", smooth=True)

    # Bold Vertical Bright-Steel Auger Drill Bit descending cleanly to Z=0.0
    b.add_cylinder((dx, 0.0, 0.46), 0.082, 0.082, 0.66, 10, "steel", bevel=0.0, smooth=True)
    b.add_cylinder((dx, 0.0, 0.085), 0.025, 0.15, 0.17, 10, "steel_bright", bevel=0.0, smooth=True)
    # Bold helical cutting flight blades along the drill shaft
    for k in range(5):
        fz = 0.16 + k * 0.105
        rad = 0.145 + 0.020 * (k / 4.0)
        b.add_cylinder((dx, 0.0, fz), rad, rad * 0.92, 0.040, 10, "steel_bright",
                       bevel=0.0, rot=(0.20, 0.14, k * 0.72), smooth=True)
    # Top drill chuck gearbox + copper drive collar
    b.add_cylinder((dx, 0.0, 0.82), 0.16, 0.14, 0.15, 8, "gunmetal", bevel=0.010, smooth=True)
    b.add_cylinder((dx, 0.0, 0.93), 0.115, 0.105, 0.09, 8, "copper", bevel=0.0, smooth=True)

    # Ochre-Yellow Armored Motor Housing (rear -X side, chunky & beveled)
    b.add_tapered_box(
        (-0.27, 0.0, 0.60),
        bottom_xy=(0.44, 0.76),
        top_xy=(0.38, 0.66),
        height=0.44,
        mat_name="ochre",
        bevel=0.020,
    )
    # Slate-teal armored side cowlings on motor block
    for sy in (-0.36, 0.36):
        b.add_box((-0.27, sy, 0.58), (0.34, 0.06, 0.30), "slate_teal", bevel=0.010)
    # Dark rear intake vent louvers (-X face)
    b.add_box((-0.49, 0.0, 0.58), (0.04, 0.44, 0.24), "gunmetal_dark", bevel=0.0)
    for vz in (-0.07, 0.0, 0.07):
        b.add_box((-0.505, 0.0, 0.58 + vz), (0.03, 0.38, 0.024), "steel_bright", bevel=0.0)
    # Subtle warm amber beacon strip on motor brow
    b.add_box((-0.25, 0.0, 0.825), (0.14, 0.46, 0.03), "amber_trim", bevel=0.0)

    # Angled Brushed-Steel Support Gantry Frame arching over drill to H=1.25
    for sy in (-0.34, 0.34):
        b.add_strut((0.36, sy, 0.38), (dx + 0.06, sy * 0.78, 1.18), 0.078, 0.078, "steel_bright", bevel=0.006)
        b.add_strut((-0.22, sy, 0.78), (dx - 0.06, sy * 0.78, 1.18), 0.078, 0.078, "steel", bevel=0.006)
        b.add_strut((0.26, sy, 0.66), (-0.10, sy * 0.90, 0.86), 0.045, 0.045, "gunmetal", bevel=0.0)
        # Dual hydraulic lift pistons flanking drill
        b.add_cylinder((dx, sy * 0.62, 0.72), 0.036, 0.036, 0.60, 6, "gunmetal", bevel=0.0)
        b.add_cylinder((dx, sy * 0.62, 0.98), 0.024, 0.024, 0.24, 6, "steel_bright", bevel=0.0)

    # Gantry Crown Cap Beam at H=1.25
    b.add_box((dx, 0.0, 1.19), (0.24, 0.64, 0.12), "steel", bevel=0.014)
    b.add_box((dx, 0.0, 1.225), (0.18, 0.44, 0.05), "ochre", bevel=0.008)

    # Side Exhaust Pipe with Copper Muffler Drum (+Y_bl -> -Z_gltf side)
    b.add_pipe_path(
        [(-0.32, 0.34, 0.66), (-0.36, 0.46, 0.68), (-0.36, 0.46, 1.12), (-0.42, 0.50, 1.17)],
        radius=0.038,
        segs=8,
        mat_name="gunmetal",
        corner_subdiv=1,
    )
    b.add_cylinder((-0.36, 0.46, 0.88), 0.064, 0.064, 0.20, 8, "copper", bevel=0.006)

    # +X Metal Output Chute (extends to X=+0.56 at conveyor height)
    b.add_box((0.36, 0.0, 0.16), (0.40, 0.36, 0.05), "steel_bright", bevel=0.005, rot=(0, 0.16, 0))
    for sy in (-0.19, 0.19):
        b.add_box((0.36, sy, 0.23), (0.40, 0.045, 0.16), "gunmetal", bevel=0.006)
    b.add_tapered_box(
        (0.32, 0.0, 0.36),
        bottom_xy=(0.30, 0.44),
        top_xy=(0.24, 0.38),
        height=0.14,
        mat_name="ochre",
        bevel=0.010,
    )
    b.add_box((0.44, 0.0, 0.06), (0.14, 0.34, 0.12), "gunmetal_dark", bevel=0.006)

    return b.build_object(ground_z=0.0)


# ---------------------------------------------------------------------------
# 3. smelter.glb — Hero Blast Smelter (1.18 x 1.18, H=1.78, +X chute)
#    Heavy bolted concrete/steel foundation plinth, riveted armor ribs,
#    deep arched grated glowing molten firebox, side pressure tank drum with
#    flanged pipes & gauge, heavy twin chimneys with soot collars!
# ---------------------------------------------------------------------------

def build_smelter() -> bpy.types.Object:
    b = ModelBuilder("smelter")

    # Heavy Stepped Concrete + Bolted Dark-Steel Foundation Plinth (1.18 x 1.18)
    b.add_box((0.0, 0.0, 0.045), (1.18, 1.18, 0.09), "concrete", bevel=0.012)
    b.add_box((0.0, 0.0, 0.125), (1.08, 1.08, 0.11), "gunmetal_dark", bevel=0.012)
    # Bolted corner steel anchor lugs & hex bolt heads locking smelter to ground
    for sx in (-0.51, 0.51):
        for sy in (-0.51, 0.51):
            b.add_box((sx, sy, 0.095), (0.17, 0.17, 0.19), "gunmetal", bevel=0.012)
            b.add_cylinder((sx * 1.03, sy * 1.03, 0.20), 0.032, 0.032, 0.03, 6, "steel_bright", bevel=0.0)

    # Heavy Dark Iron Furnace Body (0.98 x 0.98, Z=0.18..0.88)
    b.add_tapered_box(
        (0.0, 0.0, 0.53),
        bottom_xy=(1.00, 1.00),
        top_xy=(0.90, 0.90),
        height=0.70,
        mat_name="gunmetal",
        bevel=0.022,
    )
    # Vertical Reinforced Brushed-Steel Corner Pilasters with Rivet Bands
    for sx in (-0.45, 0.45):
        for sy in (-0.45, 0.45):
            b.add_box((sx, sy, 0.53), (0.15, 0.15, 0.72), "steel", bevel=0.010)
            for rz in (0.30, 0.53, 0.74):
                b.add_box((sx * 1.02, sy * 1.02, rz), (0.165, 0.165, 0.035), "gunmetal_dark", bevel=0.0)
    # Horizontal Steel Structural Belt Band & Riveted Seam Flange
    b.add_box((0.0, 0.0, 0.82), (0.99, 0.99, 0.085), "gunmetal_dark", bevel=0.008)
    b.add_box((0.0, 0.0, 0.85), (1.01, 1.01, 0.026), "steel", bevel=0.0)

    # OPEN-FRAMED Recessed Arched Glowing Molten-Orange Firebox on Front-Viewing Side (-Y_bl -> +Z_gltf!)
    # and Rear-Side (+Y_bl) with heavy arched keystone brow & grate bars
    for side in (-1.0, 1.0):
        # Heavy cast-iron hearth jambs
        for jx in (-0.23, 0.29):
            b.add_box((jx, side * 0.49, 0.47), (0.085, 0.12, 0.44), "gunmetal_dark", bevel=0.008)
        # Heavy hearth apron sill
        b.add_box((0.03, side * 0.51, 0.245), (0.60, 0.15, 0.075), "steel", bevel=0.008)
        # Arched chamfered hearth lintel brow + central keystone above firebox
        b.add_tapered_box(
            (0.03, side * 0.51, 0.705),
            bottom_xy=(0.62, 0.15),
            top_xy=(0.44, 0.10),
            height=0.115,
            mat_name="steel",
            bevel=0.010,
        )
        b.add_box((0.03, side * 0.54, 0.71), (0.11, 0.06, 0.13), "gunmetal", bevel=0.006)
        # Deep blazing molten-orange furnace firebox exposed inside the frame
        b.add_box((0.03, side * 0.495, 0.47), (0.44, 0.045, 0.37), "molten_glow", bevel=0.0)
        # 4 Vertical dark iron grate bars + horizontal cross-bar cleanly IN FRONT of the molten glow
        for gx in (-0.12, -0.02, 0.08, 0.18):
            b.add_box((gx, side * 0.532, 0.47), (0.026, 0.028, 0.38), "gunmetal_dark", bevel=0.0)
        b.add_box((0.03, side * 0.534, 0.47), (0.44, 0.024, 0.028), "gunmetal_dark", bevel=0.0)

    # Front (+X) Open-Framed Arched Glowing Hearth Throat above the Molten Output Chute
    for jy in (-0.25, 0.25):
        b.add_box((0.49, jy, 0.51), (0.11, 0.085, 0.38), "gunmetal_dark", bevel=0.008)
    b.add_box((0.495, 0.0, 0.505), (0.045, 0.42, 0.33), "molten_glow", bevel=0.0)
    for gy in (-0.12, 0.0, 0.12):
        b.add_box((0.532, gy, 0.505), (0.026, 0.028, 0.34), "gunmetal_dark", bevel=0.0)
    b.add_tapered_box(
        (0.51, 0.0, 0.72),
        bottom_xy=(0.15, 0.60),
        top_xy=(0.09, 0.46),
        height=0.11,
        mat_name="ochre",
        bevel=0.010,
    )

    # Rear (-X) Side-Mounted Pressurized Blast-Air Tank Drum on Cradle Brackets + Pressure Gauge
    b.add_cylinder((-0.52, -0.14, 0.52), 0.135, 0.135, 0.56, 12, "ochre", bevel=0.012, smooth=True)
    for tz in (0.34, 0.52, 0.70):
        b.add_hollow_tube((-0.52, -0.14, tz), 0.148, 0.134, 0.035, 12, "gunmetal_dark", smooth=True)
    # Domed top cap & steel cradle straps anchoring tank to smelter hull
    b.add_cylinder((-0.52, -0.14, 0.82), 0.130, 0.075, 0.06, 12, "steel", bevel=0.0, smooth=True)
    b.add_box((-0.45, -0.14, 0.36), (0.14, 0.18, 0.06), "gunmetal", bevel=0.005)
    b.add_box((-0.45, -0.14, 0.68), (0.14, 0.18, 0.06), "gunmetal", bevel=0.005)
    # Brass/copper pressure gauge dial on tank shoulder
    b.add_cylinder((-0.56, -0.26, 0.66), 0.052, 0.052, 0.032, 10, "copper",
                   bevel=0.0, rot=(math.pi / 2.0, 0.0, 0.35), smooth=True)
    b.add_cylinder((-0.568, -0.275, 0.66), 0.038, 0.038, 0.012, 10, "amber_trim",
                   bevel=0.0, rot=(math.pi / 2.0, 0.0, 0.35), smooth=True)
    # Thick flanged blast pipe feeding from pressure tank up into upper furnace hood
    b.add_pipe_path(
        [(-0.52, -0.14, 0.84), (-0.52, -0.14, 1.06), (-0.34, -0.14, 1.08)],
        radius=0.044, segs=8, mat_name="copper", corner_subdiv=1,
    )
    b.add_cylinder((-0.52, -0.14, 0.94), 0.062, 0.062, 0.032, 8, "gunmetal_dark", bevel=0.0)

    # Sloped Ochre-Yellow Weathered Upper Armor Hood (Z=0.86..1.24)
    b.add_tapered_box(
        (0.0, 0.0, 1.05),
        bottom_xy=(0.95, 0.95),
        top_xy=(0.74, 0.78),
        height=0.38,
        mat_name="ochre",
        bevel=0.024,
    )
    # Riveted steel spine ribs over upper hood
    for ry in (-0.28, 0.0, 0.28):
        b.add_box((0.02, ry, 1.245), (0.72, 0.045, 0.035), "steel", bevel=0.004)
    # Slate-teal armored hood shoulder panels (front & sides)
    b.add_tapered_box(
        (0.24, 0.0, 1.05),
        bottom_xy=(0.42, 0.82),
        top_xy=(0.28, 0.66),
        height=0.32,
        mat_name="slate_teal",
        bevel=0.014,
    )
    # Top armored inspection cupola on front of hood
    b.add_box((0.19, 0.0, 1.27), (0.28, 0.44, 0.10), "gunmetal", bevel=0.010)
    b.add_box((0.21, 0.0, 1.325), (0.18, 0.34, 0.034), "amber_trim", bevel=0.0)

    # Heavier Twin Beveled Steel Smokestacks rising to H=1.78 with Ribbed Soot Collars
    for sy in (-0.22, 0.22):
        b.add_tapered_box((-0.18, sy, 1.25), (0.31, 0.31), (0.24, 0.24), 0.15, "gunmetal", bevel=0.010)
        b.add_cylinder((-0.18, sy, 1.50), 0.128, 0.112, 0.48, 10, "steel",
                       bevel=0.0, smooth=True)
        # Flanged soot collars along stack shaft
        b.add_cylinder((-0.18, sy, 1.40), 0.145, 0.145, 0.042, 10, "gunmetal_dark", bevel=0.0)
        b.add_cylinder((-0.18, sy, 1.58), 0.136, 0.136, 0.040, 10, "gunmetal_dark", bevel=0.0)
        # Heavy flared dark soot-stained chimney crown
        b.add_hollow_tube((-0.18, sy, 1.735), 0.150, 0.095, 0.085, 10, "gunmetal_dark", smooth=True)
        b.add_cylinder((-0.18, sy, 1.68), 0.092, 0.092, 0.02, 10, "gunmetal_dark", bevel=0.0)

    # Thicker Curved Oxidized Copper Slag Pipes with Flanged Elbow Collars wrapping corners
    for side in (-1.0, 1.0):
        pts = [
            (-0.34, side * 0.34, 1.15),
            (-0.48, side * 0.46, 1.06),
            (-0.48, side * 0.50, 0.62),
            (-0.34, side * 0.50, 0.28),
            (-0.28, side * 0.42, 0.24),
        ]
        b.add_pipe_path(pts, 0.044, 8, "copper", corner_subdiv=1)
        b.add_cylinder((-0.48, side * 0.50, 0.80), 0.064, 0.064, 0.045, 8, "gunmetal_dark", bevel=0.0)
        b.add_cylinder((-0.48, side * 0.50, 0.52), 0.064, 0.064, 0.045, 8, "gunmetal_dark", bevel=0.0)
        b.add_cylinder((-0.48, side * 0.50, 0.32), 0.062, 0.062, 0.040, 8, "steel", bevel=0.0)

    # +X Molten Output Chute (extends to X=+0.58)
    b.add_box((0.46, 0.0, 0.14), (0.25, 0.44, 0.14), "gunmetal_dark", bevel=0.008)
    b.add_box((0.48, 0.0, 0.22), (0.21, 0.34, 0.04), "steel", bevel=0.0, rot=(0, 0.12, 0))
    b.add_box((0.47, 0.0, 0.242), (0.17, 0.20, 0.022), "molten_glow", bevel=0.0, rot=(0, 0.12, 0))
    for sy in (-0.20, 0.20):
        b.add_box((0.47, sy, 0.26), (0.23, 0.055, 0.15), "gunmetal", bevel=0.006)

    return b.build_object(ground_z=0.0)


# ---------------------------------------------------------------------------
# 4. roller_trough.glb — Heavy T1 Steel Roller-Trough (1.00 X x 0.68 Z, H=0.24)
# ---------------------------------------------------------------------------

def _add_roller_trough_assembly(b: ModelBuilder, z_offset: float = 0.0,
                                include_feet: bool = True, roller_segs: int = 10):
    """Shared heavy roller-trough rail & 6-roller assembly so track & bridge match seamlessly!"""
    # Heavy under-pan bed
    b.add_box((0.0, 0.0, z_offset + 0.075), (1.00, 0.54, 0.06), "gunmetal_dark", bevel=0.0)

    if include_feet:
        for sx in (-0.36, 0.0, 0.36):
            b.add_box((sx, 0.0, z_offset + 0.025), (0.10, 0.66, 0.05), "gunmetal", bevel=0.005)

    # Bolted Dark Gunmetal Side Channel Beams (exact 1.00 along X, outer width 0.68)
    for side in (-1.0, 1.0):
        b.add_box((0.0, side * 0.305, z_offset + 0.14), (1.00, 0.07, 0.20), "gunmetal", bevel=0.006)
        b.add_box((0.0, side * 0.305, z_offset + 0.225), (1.00, 0.080, 0.032), "steel", bevel=0.0)
        b.add_box((0.0, side * 0.305, z_offset + 0.055), (1.00, 0.080, 0.03), "gunmetal_dark", bevel=0.0)
        for rx in (-0.36, 0.0, 0.36):
            b.add_box((rx, side * 0.330, z_offset + 0.135), (0.065, 0.024, 0.16), "steel", bevel=0.0)
        # Subtle recessed warm amber guide rail along inner upper shoulder (ZERO chevrons!)
        b.add_box((0.0, side * 0.264, z_offset + 0.212), (0.98, 0.018, 0.016), "amber_trim", bevel=0.0)

    # 6 Brushed-Steel Cylindrical Rollers evenly spaced along X
    n_rollers = 6
    step = 1.0 / n_rollers
    for i in range(n_rollers):
        rx = -0.5 + (i + 0.5) * step
        b.add_cylinder(
            (rx, 0.0, z_offset + 0.155),
            0.052, 0.052, 0.52, roller_segs, "steel_bright",
            bevel=0.0, rot=(math.pi / 2.0, 0.0, 0.0), smooth=True,
        )
        for ey in (-0.23, 0.23):
            b.add_cylinder(
                (rx, ey, z_offset + 0.155),
                0.056, 0.056, 0.022, roller_segs, "gunmetal_dark",
                bevel=0.0, rot=(math.pi / 2.0, 0.0, 0.0), smooth=True,
            )


def build_roller_trough() -> bpy.types.Object:
    b = ModelBuilder("roller_trough")
    _add_roller_trough_assembly(b, z_offset=0.0, include_feet=True, roller_segs=10)
    return b.build_object(ground_z=0.0)


# ---------------------------------------------------------------------------
# 5. bridge_trough.glb — 3D Steel Truss Auto-Bridge
#    (EXACT 1.00 X x 0.86 Z, deck Y=0.14, overhead trusses to Y=0.72, piers to Y=-1.15)
# ---------------------------------------------------------------------------

def build_bridge_trough() -> bpy.types.Object:
    b = ModelBuilder("bridge_trough")

    # Heavy steel bridge deck girder slab (exact 1.00 along X, 0.86 wide along Z, top at Z=0.14)
    b.add_box((0.0, 0.0, 0.09), (1.00, 0.86, 0.10), "gunmetal", bevel=0.0)
    for side in (-1.0, 1.0):
        b.add_box((0.0, side * 0.405, 0.132), (1.00, 0.05, 0.028), "steel", bevel=0.0)
        b.add_box((0.0, side * 0.405, 0.045), (1.00, 0.05, 0.028), "steel", bevel=0.0)
    for gx in (-0.44, 0.0, 0.44):
        b.add_box((gx, 0.0, 0.025), (0.07, 0.84, 0.06), "gunmetal_dark", bevel=0.0)

    # Embedded Roller-Trough Rails & 6 Rollers aligned identically with roller_trough.glb!
    _add_roller_trough_assembly(b, z_offset=0.0, include_feet=False, roller_segs=8)

    # Twin Full Industrial Steel Truss Side Frames (flush inside X=[-0.50, +0.50], Y=±0.395, Z=0.14..0.72)
    z_bot = 0.15
    z_top = 0.695
    for side in (-1.0, 1.0):
        y_t = side * 0.395
        # Top longitudinal chord beam (reaches Z=0.72)
        b.add_box((0.0, y_t, 0.695), (1.00, 0.062, 0.050), "gunmetal", bevel=0.0)
        b.add_box((0.0, y_t, 0.712), (1.00, 0.068, 0.016), "steel_bright", bevel=0.0)

        # 3 Vertical truss posts strictly inside [-0.50, +0.50]
        for px in (-0.465, 0.0, 0.465):
            b.add_box((px, y_t, (z_bot + z_top) * 0.5), (0.062, 0.062, z_top - z_bot),
                      "gunmetal", bevel=0.0)
            # Bolted gusset plates flush inside [-0.50, +0.50]
            gx = max(-0.46, min(0.46, px))
            b.add_box((gx, y_t, z_bot + 0.03), (0.08, 0.072, 0.08), "steel", bevel=0.0)
            b.add_box((gx, y_t, z_top - 0.03), (0.08, 0.072, 0.08), "steel", bevel=0.0)

        # Double-Bay Crisp X-Bracing Diagonals on both bays
        for (x0, x1) in [(-0.455, 0.0), (0.0, 0.455)]:
            b.add_strut((x0, y_t, z_bot), (x1, y_t, z_top), 0.040, 0.040, "steel_bright", bevel=0.0)
            b.add_strut((x0, y_t, z_top), (x1, y_t, z_bot), 0.040, 0.040, "steel_bright", bevel=0.0)
            b.add_box(((x0 + x1) * 0.5, y_t, (z_bot + z_top) * 0.5),
                      (0.065, 0.056, 0.065), "gunmetal_dark", bevel=0.0)

    # Overhead Transverse Cross-Beams & Top Wind X-Bracing at Z=0.695
    for px in (-0.465, 0.0, 0.465):
        b.add_box((px, 0.0, 0.695), (0.065, 0.80, 0.050), "gunmetal", bevel=0.0)
    for (x0, x1) in [(-0.455, 0.0), (0.0, 0.455)]:
        b.add_strut((x0, -0.38, 0.695), (x1, 0.38, 0.695), 0.030, 0.030, "steel", bevel=0.0)
        b.add_strut((x0, 0.38, 0.695), (x1, -0.38, 0.695), 0.030, 0.030, "steel", bevel=0.0)

    # Stout Tapered Concrete & Steel Bridge Piers descending down to Z = -1.15
    for side in (-1.0, 1.0):
        yp = side * 0.29
        b.add_tapered_box(
            (0.0, yp, -0.585),
            bottom_xy=(0.24, 0.24),
            top_xy=(0.17, 0.17),
            height=1.13,
            mat_name="concrete",
            bevel=0.014,
        )
        b.add_box((0.0, yp, -1.09), (0.28, 0.28, 0.12), "gunmetal_dark", bevel=0.010)
        b.add_box((0.0, yp, -0.01), (0.22, 0.22, 0.08), "gunmetal", bevel=0.0)
        b.add_strut((0.0, yp, -0.34), (-0.36, yp, 0.03), 0.055, 0.055, "steel", bevel=0.0)
        b.add_strut((0.0, yp, -0.34), (0.36, yp, 0.03), 0.055, 0.055, "steel", bevel=0.0)

    # Cross-beams & X-bracing linking the two piers across Y
    for cz in (-0.34, -0.78):
        b.add_box((0.0, 0.0, cz), (0.14, 0.56, 0.09), "gunmetal", bevel=0.0)
    b.add_strut((0.0, -0.27, -0.36), (0.0, 0.27, -0.76), 0.045, 0.045, "steel", bevel=0.0)
    b.add_strut((0.0, 0.27, -0.36), (0.0, -0.27, -0.76), 0.045, 0.045, "steel", bevel=0.0)

    return b.build_object(ground_z=-1.15)


# ---------------------------------------------------------------------------
# 6. splitter.glb — Heavy Dual Splitter (0.96 x 0.96, H=0.54)
#    Intake on -X, Twin output hoods on +X (straight) and +Z_gltf (right -> -Y_bl!)
# ---------------------------------------------------------------------------

def build_splitter() -> bpy.types.Object:
    b = ModelBuilder("splitter")

    # Chamfered Heavy Gunmetal Lower Housing (0.86 x 0.86, Z=0.0..0.34)
    b.add_box((0.0, 0.0, 0.17), (0.84, 0.84, 0.34), "gunmetal", bevel=0.032)
    # 4 Grounded corner armor bumper feet
    for sx in (-0.39, 0.39):
        for sy in (-0.39, 0.39):
            b.add_box((sx, sy, 0.08), (0.16, 0.16, 0.16), "gunmetal_dark", bevel=0.014)

    # Beveled Ochre-Yellow & Slate-Teal Top Diverter Casing (Z=0.32..0.48)
    b.add_tapered_box(
        (0.0, 0.0, 0.40),
        bottom_xy=(0.82, 0.82),
        top_xy=(0.62, 0.62),
        height=0.16,
        mat_name="ochre",
        bevel=0.022,
    )
    # Slate-teal inset armor crown plate
    b.add_tapered_box(
        (0.0, 0.0, 0.45),
        bottom_xy=(0.56, 0.56),
        top_xy=(0.44, 0.44),
        height=0.09,
        mat_name="slate_teal",
        bevel=0.014,
    )
    # Central mechanical diverter actuator hub rising to H=0.54
    b.add_cylinder((0.0, 0.0, 0.50), 0.16, 0.13, 0.08, 8, "gunmetal",
                   bevel=0.008, rot=(0, 0, math.pi / 8), smooth=False)
    b.add_cylinder((0.0, 0.0, 0.52), 0.08, 0.07, 0.04, 10, "steel_bright", bevel=0.004)
    # Small copper hydraulic feed pipe on top deck
    b.add_pipe_path([(-0.24, 0.24, 0.43), (-0.18, 0.18, 0.50), (-0.08, 0.08, 0.50)],
                    0.020, 8, "copper", corner_subdiv=1)

    # Helper for conveyor tunnel hoods (intake vs output)
    def add_port_hood(direction: str, is_output: bool):
        # direction: '-X' (intake), '+X' (straight output), '-Y' (right output -> +Z in glTF!)
        if direction == "-X":
            pos = (-0.42, 0.0)
            rot_z = math.pi
        elif direction == "+X":
            pos = (0.42, 0.0)
            rot_z = 0.0
        elif direction == "-Y":
            pos = (0.0, -0.42)
            rot_z = -math.pi / 2.0
        else:
            raise ValueError(direction)

        ca, sa = math.cos(rot_z), math.sin(rot_z)

        def to_world(lx, ly, lz):
            return (pos[0] + lx * ca - ly * sa, pos[1] + lx * sa + ly * ca, lz)

        # Hood side cheeks
        for sy in (-0.28, 0.28):
            b.add_box(to_world(0.0, sy, 0.15), (0.12, 0.07, 0.30), "gunmetal",
                      bevel=0.008, rot=(0, 0, rot_z))
        # Hood top visor arch
        b.add_box(to_world(0.0, 0.0, 0.28), (0.13, 0.62, 0.07),
                  "ochre" if is_output else "steel", bevel=0.010, rot=(0, 0, rot_z))
        # Recessed dark tunnel throat
        b.add_box(to_world(-0.02, 0.0, 0.14), (0.06, 0.48, 0.22), "gunmetal_dark",
                  bevel=0.004, rot=(0, 0, rot_z))
        # Steel entry/exit roller sitting at exact roller-trough height (Z=0.155)
        b.add_cylinder(
            to_world(0.02, 0.0, 0.155),
            0.048, 0.048, 0.48, 10, "steel_bright",
            bevel=0.004, rot=(math.pi / 2.0, 0.0, rot_z), smooth=True,
        )
        # Floor sill lip
        b.add_box(to_world(0.0, 0.0, 0.05), (0.12, 0.56, 0.10), "gunmetal_dark",
                  bevel=0.006, rot=(0, 0, rot_z))
        # Output indicator: subtle warm amber status bar on top lip of output hoods
        if is_output:
            b.add_box(to_world(0.04, 0.0, 0.315), (0.032, 0.36, 0.022), "amber_trim",
                      bevel=0.003, rot=(0, 0, rot_z))
        else:
            # Intake steel chevron-free bumper rim
            b.add_box(to_world(0.04, 0.0, 0.315), (0.032, 0.36, 0.022), "slate_teal",
                      bevel=0.003, rot=(0, 0, rot_z))

    add_port_hood("-X", is_output=False)   # Intake on -X
    add_port_hood("+X", is_output=True)    # Straight output on +X
    add_port_hood("-Y", is_output=True)    # Right output on +Z in glTF (-Y in Blender!)

    # Closed Armored Left Wall (+Y_bl -> -Z_gltf) with bolted slate-teal service hatch
    b.add_box((0.0, 0.43, 0.18), (0.48, 0.04, 0.24), "slate_teal", bevel=0.008)
    for rx in (-0.16, 0.0, 0.16):
        b.add_box((rx, 0.45, 0.18), (0.04, 0.03, 0.20), "steel", bevel=0.004)

    return b.build_object(ground_z=0.0)


# ---------------------------------------------------------------------------
# 7. bastion_wall.glb — Ferro-Steel Bastion Wall
#    (1.02 along Z_gltf/Y_bl, 0.94 along X, height 1.00, glacis facing +X)
# ---------------------------------------------------------------------------

def build_bastion_wall() -> bpy.types.Object:
    b = ModelBuilder("bastion_wall")

    # Heavy Grounded Concrete & Iron Foundation Plinth (X=-0.47..+0.47, Y=-0.51..+0.51)
    b.add_box((0.0, 0.0, 0.05), (0.96, 1.02, 0.10), "concrete", bevel=0.010)
    b.add_box((0.0, 0.0, 0.14), (0.90, 1.02, 0.16), "gunmetal_dark", bevel=0.014)

    # Sloped Heavy Ferro-Steel Front Glacis Body (sloping back from +X base up to parapet)
    b.add_tapered_box(
        (0.0, 0.0, 0.52),
        bottom_xy=(0.82, 1.02),
        top_xy=(0.54, 1.02),
        height=0.66,
        mat_name="gunmetal",
        top_offset_xy=(-0.14, 0.0),
        bevel=0.014,
    )

    # Proud Sloped Slate-Teal Armored Glacis Hull Panels between the 3 buttress ribs
    for sy in (-0.19, 0.19):
        b.add_tapered_box(
            (0.28, sy, 0.51),
            bottom_xy=(0.24, 0.29),
            top_xy=(0.14, 0.29),
            height=0.49,
            mat_name="slate_teal",
            top_offset_xy=(-0.11, 0.0),
            bevel=0.010,
        )

    # 3 Bold Vertical Brushed-Steel Armored Buttress Ribs on +X glacis face
    for ry in (-0.38, 0.0, 0.38):
        b.add_tapered_box(
            (0.29, ry, 0.45),
            bottom_xy=(0.37, 0.12),
            top_xy=(0.16, 0.108),
            height=0.74,
            mat_name="steel_bright",
            top_offset_xy=(-0.11, 0.0),
            bevel=0.010,
        )
        # Heavy angled foot spur knee
        b.add_tapered_box(
            (0.38, ry, 0.17),
            bottom_xy=(0.18, 0.145),
            top_xy=(0.10, 0.12),
            height=0.23,
            mat_name="steel",
            top_offset_xy=(-0.04, 0.0),
            bevel=0.008,
        )

    # Stepped Top Parapet Deck & Merlon Crenellations (reaching H=1.00)
    b.add_tapered_box(
        (0.05, 0.0, 0.89),
        bottom_xy=(0.36, 1.02),
        top_xy=(0.28, 1.02),
        height=0.16,
        mat_name="steel",
        bevel=0.012,
    )
    # Armored crenellation merlon blocks + weathered ochre top cap plates
    for my in (-0.28, 0.28):
        b.add_box((0.06, my, 0.965), (0.22, 0.38, 0.07), "ochre", bevel=0.008)
    b.add_box((0.06, 0.0, 0.942), (0.18, 0.18, 0.036), "gunmetal_dark", bevel=0.005)
    # Subtle warm amber perimeter beacon bar inset beneath upper glacis lip
    b.add_box((0.23, 0.0, 0.815), (0.045, 0.88, 0.032), "amber_trim", bevel=0.0)

    # Rear Stepped Parapet Walkway Deck (-X side, Z=0.58..0.68)
    b.add_box((-0.26, 0.0, 0.62), (0.34, 1.02, 0.10), "steel_bright", bevel=0.006)
    b.add_box((-0.41, 0.0, 0.70), (0.06, 1.02, 0.08), "gunmetal", bevel=0.006)
    for ry in (-0.36, 0.0, 0.36):
        b.add_box((-0.41, ry, 0.38), (0.08, 0.10, 0.48), "steel", bevel=0.006)

    return b.build_object(ground_z=0.0)


# ---------------------------------------------------------------------------
# 8. pine_tree.glb — Rugged Multi-Branch Alpine Spruce / Pine (H=1.88)
#    Organic irregular clustered multi-branch conifer boughs (NO smooth cones!)
# ---------------------------------------------------------------------------

def build_pine_tree() -> bpy.types.Object:
    b = ModelBuilder("pine_tree")
    rng = random.Random(2026)

    # Tapered rough dark-bark trunk with slight organic lean
    b.add_cylinder((0.0, 0.0, 0.78), 0.115, 0.022, 1.56, 8, "bark",
                   bevel=0.0, smooth=False)
    # 5 irregular flared roots grounded cleanly at Z=0
    for k in range(5):
        ang = math.radians(18 + 72 * k) + rng.uniform(-0.18, 0.18)
        ca, sa = math.cos(ang), math.sin(ang)
        b.add_tapered_box(
            (ca * 0.105, sa * 0.105, 0.095),
            bottom_xy=(0.16, 0.085),
            top_xy=(0.06, 0.05),
            height=0.19,
            mat_name="bark",
            top_offset_xy=(-0.06, 0.0),
            bevel=0.006,
            rot=(0, 0, ang),
        )

    def add_bough_frond(origin_z: float, azim: float, length: float, width: float,
                        thick: float, droop_ang: float, mat_name: str, seed_i: int):
        """Sculpts a jagged, organic drooping pine branch cluster radiating outward from trunk."""
        r_loc = random.Random(seed_i)
        ca, sa = math.cos(azim), math.sin(azim)
        # Main elongated angular bough pad with drooping tip
        sub = bmesh.new()
        l1 = length * 0.42
        l2 = length * 0.78
        l3 = length
        w1 = width * 0.56
        w2 = width * 0.42
        d1 = -math.sin(droop_ang) * l1
        d2 = -math.sin(droop_ang) * l2 - 0.035
        d3 = -math.sin(droop_ang) * l3 - 0.085

        # Trunk base attachment
        v_root_t = sub.verts.new((0.02, 0.0, thick * 0.75))
        v_root_b = sub.verts.new((0.02, 0.0, -thick * 0.35))
        # Mid-inner flared needles
        v_m1_l = sub.verts.new((l1,  w1 * r_loc.uniform(0.85, 1.15), d1 - thick * 0.15))
        v_m1_r = sub.verts.new((l1, -w1 * r_loc.uniform(0.85, 1.15), d1 - thick * 0.15))
        v_m1_c = sub.verts.new((l1 * 1.04, 0.0, d1 + thick * 0.85))
        # Outer forked needles
        v_m2_l = sub.verts.new((l2,  w2 * r_loc.uniform(0.80, 1.15), d2 - thick * 0.10))
        v_m2_r = sub.verts.new((l2, -w2 * r_loc.uniform(0.80, 1.15), d2 - thick * 0.10))
        v_m2_c = sub.verts.new((l2 * 1.02, 0.0, d2 + thick * 0.50))
        # Pointed jagged branch tip
        v_tip  = sub.verts.new((l3, r_loc.uniform(-0.04, 0.04), d3))

        # Upper needle canopy facets
        sub.faces.new((v_root_t, v_m1_r, v_m1_c))
        sub.faces.new((v_root_t, v_m1_c, v_m1_l))
        sub.faces.new((v_m1_c, v_m1_r, v_m2_r, v_m2_c))
        sub.faces.new((v_m1_l, v_m1_c, v_m2_c, v_m2_l))
        sub.faces.new((v_m2_c, v_m2_r, v_tip))
        sub.faces.new((v_m2_l, v_m2_c, v_tip))
        # Underside facets for solid shadow volume
        sub.faces.new((v_root_b, v_m1_l, v_m1_r))
        sub.faces.new((v_m1_r, v_m1_l, v_m2_l, v_m2_r))
        sub.faces.new((v_m2_r, v_m2_l, v_tip))
        sub.faces.new((v_root_t, v_m1_l, v_root_b))
        sub.faces.new((v_root_b, v_m1_r, v_root_t))

        bmesh.ops.recalc_face_normals(sub, faces=sub.faces)
        for f in sub.faces:
            f.smooth = False
        roll = r_loc.uniform(-0.14, 0.14)
        xf = Matrix.Translation(Vector((0.0, 0.0, origin_z))) @ Euler((roll, 0.0, azim), "XYZ").to_matrix().to_4x4()
        b._merge_sub_bmesh(sub, mat_name, xf)

    # 7 Irregular Whorls of Individual Clustered Alpine Boughs (rich, airy, rugged silhouette!)
    whorls = [
        # (z_origin, n_boughs, length, width, thick, droop, mat_cycle)
        (0.36, 7, 0.58, 0.34, 0.11, 0.24, ("pine_dark", "pine_mid")),
        (0.56, 7, 0.53, 0.31, 0.10, 0.22, ("pine_mid", "pine_dark")),
        (0.77, 6, 0.47, 0.29, 0.095, 0.20, ("pine_dark", "pine_light")),
        (0.97, 6, 0.41, 0.26, 0.090, 0.18, ("pine_mid", "pine_light")),
        (1.17, 5, 0.34, 0.23, 0.085, 0.15, ("pine_dark", "pine_mid")),
        (1.36, 5, 0.27, 0.19, 0.075, 0.12, ("pine_mid", "pine_light")),
        (1.54, 4, 0.20, 0.15, 0.065, 0.08, ("pine_light", "pine_mid")),
    ]
    seed_ctr = 900
    for w_idx, (zw, nb, blen, bwid, bthk, bdroop, mats) in enumerate(whorls):
        base_rot = w_idx * 0.78 + rng.uniform(-0.12, 0.12)
        for j in range(nb):
            seed_ctr += 1
            az = base_rot + (2.0 * math.pi * j / nb) + rng.uniform(-0.22, 0.22)
            # Occasional organic branch length asymmetry so every tree silhouette reads wild & alpine
            l_var = blen * rng.uniform(0.80, 1.18)
            w_var = bwid * rng.uniform(0.84, 1.16)
            z_var = zw + rng.uniform(-0.045, 0.045)
            mat_name = mats[(j + w_idx) % len(mats)]
            add_bough_frond(z_var, az, l_var, w_var, bthk, bdroop + rng.uniform(-0.05, 0.06), mat_name, seed_ctr)

    # Rugged tapered needle crown spire at top (Z=1.58..1.88)
    b.add_pine_bough_tier(
        z_base=1.58, height=0.30, r_outer=0.14, r_inner=0.07,
        lobes=5, seed=999, mat_name="pine_light", rot_offset=0.4, droop=0.02,
    )

    return b.build_object(ground_z=0.0, sharp_angle_deg=18.0)


# ---------------------------------------------------------------------------
# 9. ore_cluster.glb — Faceted Mineral Outcrop (0.85 wide, 0.42 tall)
# ---------------------------------------------------------------------------

def build_ore_cluster() -> bpy.types.Object:
    b = ModelBuilder("ore_cluster")

    # Angular dark stone bedrock base mound
    b.add_faceted_rock(
        (0.0, 0.0, 0.04), (0.43, 0.40, 0.11),
        seed=501, mat_name="bedrock", subdivisions=2, clip_z_min=0.0, jitter=0.16,
    )

    # Cluster of 7 jagged angular mineral ore shards rising from stone base
    shards = [
        # (center, radii, rot, seed)
        ((0.02, -0.02, 0.18),  (0.16, 0.14, 0.22), (0.14, -0.10, 0.3),  601),  # hero peak ~0.42
        ((-0.20, 0.12, 0.13),  (0.14, 0.12, 0.17), (-0.28, -0.22, 1.1), 602),
        ((0.22, 0.14, 0.12),   (0.13, 0.11, 0.16), (-0.22, 0.30, 2.0),  603),
        ((-0.16, -0.19, 0.11), (0.13, 0.12, 0.15), (0.30, -0.18, 0.8),  604),
        ((0.20, -0.16, 0.11),  (0.12, 0.11, 0.14), (0.26, 0.24, 1.7),   605),
        ((0.0, 0.24, 0.09),    (0.11, 0.10, 0.12), (-0.34, 0.05, 2.5),  606),
        ((-0.28, -0.02, 0.08), (0.10, 0.09, 0.10), (0.10, -0.36, 0.4),  607),
    ]
    for (c, rads, rot, sd) in shards:
        b.add_faceted_rock(c, rads, seed=sd, mat_name="ore_mineral",
                           subdivisions=1, clip_z_min=0.0, rot=rot, jitter=0.22)

    return b.build_object(ground_z=0.0, sharp_angle_deg=15.0)


# ---------------------------------------------------------------------------
# 10. item_ore.glb — Chunky Faceted Raw Iron Ore Nugget (0.26 wide)
# ---------------------------------------------------------------------------

def build_item_ore() -> bpy.types.Object:
    b = ModelBuilder("item_ore")
    b.add_faceted_rock(
        (0.0, 0.0, 0.095), (0.140, 0.130, 0.105),
        seed=701, mat_name="iron_ore", subdivisions=1, clip_z_min=0.0,
        rot=(0.15, -0.12, 0.4), jitter=0.22,
    )
    b.add_faceted_rock(
        (0.062, -0.032, 0.085), (0.082, 0.075, 0.078),
        seed=702, mat_name="iron_rust", subdivisions=1, clip_z_min=0.0,
        rot=(-0.2, 0.28, 1.1), jitter=0.20,
    )
    b.add_faceted_rock(
        (-0.056, 0.044, 0.075), (0.072, 0.068, 0.070),
        seed=703, mat_name="iron_ore", subdivisions=1, clip_z_min=0.0,
        rot=(0.25, -0.15, 2.2), jitter=0.18,
    )
    return b.build_object(ground_z=0.0, sharp_angle_deg=15.0)


# ---------------------------------------------------------------------------
# 11. item_plate.glb — Crisp Beveled Industrial Steel Ingot/Plate (0.30 x 0.22 x 0.10)
# ---------------------------------------------------------------------------

def build_item_plate() -> bpy.types.Object:
    b = ModelBuilder("item_plate")
    b.add_tapered_box(
        (0.0, 0.0, 0.045),
        bottom_xy=(0.30, 0.22),
        top_xy=(0.255, 0.175),
        height=0.09,
        mat_name="steel_bright",
        bevel=0.012,
    )
    for sy in (-0.052, 0.052):
        b.add_box((0.0, sy, 0.093), (0.21, 0.036, 0.014), "steel_bright", bevel=0.004)
    b.add_box((0.0, 0.0, 0.089), (0.18, 0.045, 0.008), "steel", bevel=0.0)
    for sx in (-0.135, 0.135):
        b.add_box((sx, 0.0, 0.032), (0.025, 0.10, 0.036), "steel", bevel=0.004)
    return b.build_object(ground_z=0.0)


# ---------------------------------------------------------------------------
# 12. item_coal.glb — Faceted Matte-Dark Coal Lump (0.25 wide)
# ---------------------------------------------------------------------------

def build_item_coal() -> bpy.types.Object:
    b = ModelBuilder("item_coal")
    b.add_faceted_rock(
        (-0.012, 0.0, 0.095), (0.132, 0.122, 0.100),
        seed=801, mat_name="coal", subdivisions=1, clip_z_min=0.0,
        rot=(0.20, 0.14, 0.7), jitter=0.25,
    )
    b.add_faceted_rock(
        (0.058, 0.028, 0.080), (0.080, 0.074, 0.074),
        seed=802, mat_name="coal", subdivisions=1, clip_z_min=0.0,
        rot=(-0.18, -0.25, 1.8), jitter=0.24,
    )
    return b.build_object(ground_z=0.0, sharp_angle_deg=15.0)


# ---------------------------------------------------------------------------
# Export & Verification Utilities
# ---------------------------------------------------------------------------

ALL_MODELS = [
    ("core",          build_core,          "Central Core"),
    ("miner",         build_miner,         "Ore Miner"),
    ("smelter",       build_smelter,       "Blast Smelter"),
    ("roller_trough", build_roller_trough, "Roller-Trough"),
    ("bridge_trough", build_bridge_trough, "Steel Truss Bridge"),
    ("splitter",      build_splitter,      "Dual Splitter"),
    ("bastion_wall",  build_bastion_wall,  "Bastion Wall"),
    ("pine_tree",     build_pine_tree,     "Alpine Pine"),
    ("ore_cluster",   build_ore_cluster,   "Ore Cluster"),
    ("item_ore",      build_item_ore,      "Item: Raw Ore"),
    ("item_plate",    build_item_plate,    "Item: Steel Plate"),
    ("item_coal",     build_item_coal,     "Item: Coal"),
]


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def inspect_glb(filepath: str):
    """Reads GLB binary JSON header to report exact glTF Y-up bounding box, tris, and materials."""
    size_bytes = os.path.getsize(filepath)
    with open(filepath, "rb") as f:
        f.read(12)  # magic, version, length
        chunk_len, _chunk_type = struct.unpack("<II", f.read(8))
        gltf = json.loads(f.read(chunk_len))

    accessors = gltf.get("accessors", [])
    pos_mins = []
    pos_maxs = []
    total_tris = 0
    has_uvs = True
    for mesh in gltf.get("meshes", []):
        for prim in mesh.get("primitives", []):
            pos_idx = prim["attributes"].get("POSITION")
            if "TEXCOORD_0" not in prim["attributes"]:
                has_uvs = False
            if pos_idx is not None:
                acc = accessors[pos_idx]
                if "min" in acc and "max" in acc:
                    pos_mins.append(acc["min"])
                    pos_maxs.append(acc["max"])
            if "indices" in prim:
                total_tris += accessors[prim["indices"]]["count"] // 3
            elif pos_idx is not None:
                total_tris += accessors[pos_idx]["count"] // 3

    bmin = [min(p[i] for p in pos_mins) for i in range(3)]
    bmax = [max(p[i] for p in pos_maxs) for i in range(3)]
    dims = [bmax[i] - bmin[i] for i in range(3)]
    mats = [m.get("name") for m in gltf.get("materials", [])]
    nodes = gltf.get("nodes", [])
    has_node_xform = any(
        any(k in n for k in ("translation", "rotation", "scale", "matrix"))
        for n in nodes
    )
    return dict(
        size_bytes=size_bytes,
        tris=total_tris,
        bmin=bmin,
        bmax=bmax,
        dims=dims,
        materials=mats,
        has_node_xform=has_node_xform,
        has_uvs=has_uvs,
    )


def export_all_models():
    os.makedirs(MODELS_DIR, exist_ok=True)
    report = []
    for name, builder_fn, label in ALL_MODELS:
        clear_scene()
        obj = builder_fn()
        bpy.ops.object.select_all(action="DESELECT")
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        # Apply transforms so glTF node transform is exact identity and vertices are grounded!
        bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

        out_path = os.path.join(MODELS_DIR, f"{name}.glb")
        bpy.ops.export_scene.gltf(
            filepath=out_path,
            export_format="GLB",
            export_yup=True,
            export_apply=True,
            export_normals=True,
            export_texcoords=True,
            export_materials="EXPORT",
            export_lights=False,
            export_cameras=False,
            use_selection=True,
        )
        info = inspect_glb(out_path)
        info["name"] = name
        info["label"] = label
        info["path"] = out_path
        report.append(info)
        print(
            f"[EXPORT] {name:14s} | {info['tris']:5d} tris | "
            f"{info['size_bytes']/1024:6.1f} KB | UVs={info['has_uvs']} | "
            f"X[{info['bmin'][0]:+.2f},{info['bmax'][0]:+.2f}] "
            f"Y[{info['bmin'][1]:+.2f},{info['bmax'][1]:+.2f}] "
            f"Z[{info['bmin'][2]:+.2f},{info['bmax'][2]:+.2f}] | "
            f"dims=({info['dims'][0]:.2f}x{info['dims'][1]:.2f}x{info['dims'][2]:.2f})"
        )
    return report


# ---------------------------------------------------------------------------
# Lit Golden-Hour Multi-Object Showcase Contact Sheet Renderer
# ---------------------------------------------------------------------------

def render_contact_sheet():
    os.makedirs(RENDERS_DIR, exist_ok=True)
    clear_scene()

    # Enable Cycles CPU with denoising for crisp PBR shadows, metallic reflections & emissive glow
    try:
        bpy.ops.preferences.addon_enable(module="cycles")
    except Exception:
        pass
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 48
    scene.cycles.use_denoising = True
    scene.cycles.max_bounces = 6
    scene.render.resolution_x = 1920
    scene.render.resolution_y = 1200
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.view_settings.view_transform = "AgX"
    try:
        scene.view_settings.look = "AgX - Medium High Contrast"
    except Exception:
        pass
    scene.view_settings.exposure = 0.55

    # Cool alpine dusk-sky world ambient fill so dark gunmetal bevels catch crisp sky reflections
    world = bpy.data.worlds.new("StudioWorld")
    scene.world = world
    if world.node_tree is None:
        world.use_nodes = True
    bg = world.node_tree.nodes.get("Background")
    bg.inputs["Color"].default_value = hex_to_linear("#2e4157")
    bg.inputs["Strength"].default_value = 0.85

    # Layout: 4 columns x 3 rows with generous spacing so labels & silhouettes never overlap
    cols = 4
    rows = 3
    spacing_x = 2.95
    spacing_y = 3.20

    # Dark slate studio floor with subtle bevel tile pads (and a cutaway gorge trench under bridge_trough!)
    floor_mat = bpy.data.materials.new("StudioFloor")
    bsdf = floor_mat.node_tree.nodes["Principled BSDF"]
    bsdf.inputs["Base Color"].default_value = hex_to_linear("#1e242b")
    bsdf.inputs["Metallic"].default_value = 0.08
    bsdf.inputs["Roughness"].default_value = 0.68

    pad_mat = bpy.data.materials.new("StudioPad")
    bsdf_p = pad_mat.node_tree.nodes["Principled BSDF"]
    bsdf_p.inputs["Base Color"].default_value = hex_to_linear("#29313b")
    bsdf_p.inputs["Metallic"].default_value = 0.14
    bsdf_p.inputs["Roughness"].default_value = 0.54

    label_mat = bpy.data.materials.new("LabelText")
    bsdf_l = label_mat.node_tree.nodes["Principled BSDF"]
    bsdf_l.inputs["Base Color"].default_value = hex_to_linear("#d8e0e8")
    bsdf_l.inputs["Emission Color"].default_value = hex_to_linear("#d8e0e8")
    bsdf_l.inputs["Emission Strength"].default_value = 0.7

    gorge_mat = bpy.data.materials.new("GorgeWall")
    bsdf_g = gorge_mat.node_tree.nodes["Principled BSDF"]
    bsdf_g.inputs["Base Color"].default_value = hex_to_linear("#172a30")
    bsdf_g.inputs["Metallic"].default_value = 0.05
    bsdf_g.inputs["Roughness"].default_value = 0.40

    # Large background studio sweep plane slightly below pads (-0.04)
    bpy.ops.mesh.primitive_plane_add(size=40.0, location=(0.0, 0.0, -0.04))
    bg_plane = bpy.context.active_object
    bg_plane.data.materials.append(floor_mat)

    for idx, (name, builder_fn, label) in enumerate(ALL_MODELS):
        col = idx % cols
        row = idx // cols
        cx = (col - (cols - 1) * 0.5) * spacing_x
        cy = ((rows - 1) * 0.5 - row) * spacing_y

        obj = builder_fn()
        if name == "bridge_trough":
            # Elevate the bridge slightly on a cutaway showcase diorama so piers down to -1.15 are visible!
            obj.location = (cx, cy, 0.62)
            # Two cutaway abutment cliff ledges on -X and +X sides at bridge deck level
            for sx in (-0.82, 0.82):
                bpy.ops.mesh.primitive_cube_add(size=1.0, location=(cx + sx, cy, 0.31))
                abut = bpy.context.active_object
                abut.scale = (0.64, 1.35, 0.62)
                abut.data.materials.append(pad_mat)
            # Turquoise gorge water strip underneath piers
            bpy.ops.mesh.primitive_cube_add(size=1.0, location=(cx, cy, -0.02))
            water = bpy.context.active_object
            water.scale = (1.10, 1.30, 0.04)
            water.data.materials.append(gorge_mat)
        elif name.startswith("item_"):
            # Show BOTH true 1x scale item (left) AND 2.6x close-up inspection copy (right) on studio tile
            bpy.ops.mesh.primitive_cube_add(size=1.0, location=(cx, cy, -0.02))
            pad = bpy.context.active_object
            pad.scale = (2.15, 2.05, 0.04)
            pad.data.materials.append(pad_mat)

            obj.location = (cx - 0.52, cy, 0.0)
            dup = obj.copy()
            dup.data = obj.data
            bpy.context.collection.objects.link(dup)
            dup.location = (cx + 0.25, cy, 0.0)
            dup.scale = (2.6, 2.6, 2.6)
            dup.rotation_euler = (0.0, 0.0, 0.4)
        else:
            # Grounded studio tile plinth with top surface at exact Z = 0.0
            bpy.ops.mesh.primitive_cube_add(size=1.0, location=(cx, cy, -0.02))
            pad = bpy.context.active_object
            pad.scale = (2.15, 2.05, 0.04)
            pad.data.materials.append(pad_mat)
            obj.location = (cx, cy, 0.0)

        # Clean studio label on front edge of pad
        bpy.ops.object.text_add(location=(cx, cy - 0.90, 0.008))
        txt = bpy.context.active_object
        txt.data.body = f"{name}.glb"
        txt.data.align_x = "CENTER"
        txt.data.align_y = "CENTER"
        txt.data.size = 0.165
        txt.data.materials.append(label_mat)

    # Golden-Hour Key Sun (angled from front-right-high so front glacis, fireboxes & bevels gleam!)
    sun_data = bpy.data.lights.new(name="GoldenSun", type="SUN")
    sun_data.energy = 6.0
    sun_data.color = (1.0, 0.84, 0.62)
    sun_data.angle = math.radians(2.5)
    sun_obj = bpy.data.objects.new(name="GoldenSun", object_data=sun_data)
    bpy.context.collection.objects.link(sun_obj)
    sun_obj.rotation_euler = Euler((math.radians(46), math.radians(22), math.radians(-32)), "XYZ")

    # Cool Sky Rim / Fill Area Light from back-left so dark gunmetal bevels pop cleanly
    rim_data = bpy.data.lights.new(name="CoolRim", type="AREA")
    rim_data.energy = 520.0
    rim_data.color = (0.64, 0.82, 1.0)
    rim_data.size = 11.0
    rim_obj = bpy.data.objects.new(name="CoolRim", object_data=rim_data)
    bpy.context.collection.objects.link(rim_obj)
    rim_obj.location = (-6.5, 7.5, 6.5)
    direction = Vector((0.0, 0.0, 0.5)) - rim_obj.location
    rim_obj.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()

    # Subtle Warm Front-Low Bounce Fill so furnace & underside details read crisply
    fill_data = bpy.data.lights.new(name="WarmFill", type="AREA")
    fill_data.energy = 210.0
    fill_data.color = (1.0, 0.88, 0.72)
    fill_data.size = 10.0
    fill_obj = bpy.data.objects.new(name="WarmFill", object_data=fill_data)
    bpy.context.collection.objects.link(fill_obj)
    fill_obj.location = (5.0, -9.0, 3.8)
    direction_f = Vector((0.0, 0.0, 0.4)) - fill_obj.location
    fill_obj.rotation_euler = direction_f.to_track_quat("-Z", "Y").to_euler()

    # Isometric / Tilted 2.5D Studio Camera framing the entire 4x3 grid cleanly
    cam_data = bpy.data.cameras.new(name="ShowcaseCam")
    cam_data.type = "ORTHO"
    cam_data.ortho_scale = 13.8
    cam_obj = bpy.data.objects.new(name="ShowcaseCam", object_data=cam_data)
    bpy.context.collection.objects.link(cam_obj)
    cam_obj.location = (4.6, -9.8, 8.2)
    target = Vector((0.0, 0.15, 0.35))
    cam_obj.rotation_euler = (target - cam_obj.location).to_track_quat("-Z", "Y").to_euler()
    scene.camera = cam_obj

    scene.render.filepath = CONTACT_SHEET_PATH
    bpy.ops.render.render(write_still=True)
    print(f"[RENDER] Saved contact sheet: {CONTACT_SHEET_PATH}")


def main():
    report = export_all_models()
    if "--no-sheet" not in sys.argv:
        render_contact_sheet()
    print("\n=== ASSET EXPORT SUMMARY ===")
    for r in report:
        print(
            f"  {r['name']}.glb : {r['tris']} tris, {r['size_bytes']} bytes, UVs={r['has_uvs']}, "
            f"Y=[{r['bmin'][1]:.3f}..{r['bmax'][1]:.3f}], "
            f"X=[{r['bmin'][0]:.3f}..{r['bmax'][0]:.3f}], "
            f"Z=[{r['bmin'][2]:.3f}..{r['bmax'][2]:.3f}]"
        )


if __name__ == "__main__":
    main()
