"""
Larus Arturia-Grade 3D Hardware Control Renderer (Blender 4.3 Cycles GPU / OptiX)
=================================================================================
Renders genuine photorealistic studio-lit 3D hardware controls with real Cycles
anisotropic CNC-lathed aluminum caps, fluted bakelite skirts, concave saddle
fader caps, convex chrome-bezel glass jewel LEDs, Phillips machine screws, and
Switchcraft 1/4" hex patchbay jacks on transparent ShadowCatcher PNGs.

Knobs are rendered as true Arturia V-Collection 31-frame vertical filmstrips
(270 deg clockwise sweep from 7:30 to 4:30) so studio key-light reflections stay
physically locked to the studio softbox while flutes, pointers, and cast shadows
rotate smoothly in real 3D!

Usage:
  Preview (1 hero frame per knob + all static faders/LEDs/hardware, ~20s):
    blender --background --python d:\larus\scripts\render_arturia_hardware.py -- --preview

  Full Production (31-frame knob filmstrips + all static assets, ~2 min):
    blender --background --python d:\larus\scripts\render_arturia_hardware.py
"""

import bpy
import bmesh
import math
import os
import sys
import tempfile
import numpy as np
from mathutils import Vector, Euler

OUT_DIR = r"d:\larus\Assets\Hardware"
os.makedirs(OUT_DIR, exist_ok=True)

PREVIEW_MODE = ("--preview" in sys.argv)
KNOB_FRAMES  = 1 if PREVIEW_MODE else 31

# ----------------------------------------------------------------------------
# 1. Studio Scene, Cycles OptiX GPU, AgX Color Management & Studio Lighting
# ----------------------------------------------------------------------------
def setup_studio():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'

    prefs = bpy.context.preferences.addons['cycles'].preferences
    device_set = False
    for backend in ('OPTIX', 'CUDA', 'HIP', 'ONEAPI'):
        try:
            prefs.compute_device_type = backend
            prefs.get_devices()
            gpus = [d for d in prefs.devices if d.type == backend]
            if gpus:
                for d in prefs.devices:
                    d.use = (d.type == backend)
                scene.cycles.device = 'GPU'
                print(f"[LARUS HW] Using Cycles GPU: {backend} ({gpus[0].name})")
                device_set = True
                break
        except Exception:
            pass
    if not device_set:
        scene.cycles.device = 'CPU'
        print("[LARUS HW] Using Cycles CPU")

    scene.cycles.samples = 48 if not PREVIEW_MODE else 40
    scene.cycles.use_adaptive_sampling = True
    scene.cycles.adaptive_threshold = 0.015
    scene.cycles.use_denoising = True
    scene.cycles.max_bounces = 8
    scene.cycles.diffuse_bounces = 3
    scene.cycles.glossy_bounces = 4
    scene.cycles.transmission_bounces = 6
    scene.cycles.transparent_max_bounces = 4
    scene.cycles.sample_clamp_indirect = 8.0

    scene.render.film_transparent = True
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGBA'
    scene.render.image_settings.color_depth = '8'
    scene.render.image_settings.compression = 85

    try:
        scene.view_settings.view_transform = 'AgX'
        scene.view_settings.look = 'AgX - Punchy'
    except Exception:
        scene.view_settings.view_transform = 'Filmic'
    scene.view_settings.exposure = 0.25

    # Clean dark studio cyclorama world with subtle overhead gradient for metallic reflections!
    world = bpy.data.worlds.new("ArturiaHWStudio")
    scene.world = world
    world.use_nodes = True
    wnodes = world.node_tree.nodes
    wlinks = world.node_tree.links
    wnodes.clear()
    out_w = wnodes.new('ShaderNodeOutputWorld')
    bg = wnodes.new('ShaderNodeBackground')
    texc = wnodes.new('ShaderNodeTexCoord')
    sep = wnodes.new('ShaderNodeSeparateXYZ')
    ramp = wnodes.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].position = 0.0
    ramp.color_ramp.elements[0].color = (0.04, 0.043, 0.050, 1.0)
    ramp.color_ramp.elements[1].position = 0.65
    ramp.color_ramp.elements[1].color = (0.28, 0.30, 0.34, 1.0)
    bg.inputs['Strength'].default_value = 0.65
    wlinks.new(texc.outputs['Generated'], sep.inputs['Vector'])
    wlinks.new(sep.outputs['Z'], ramp.inputs['Fac'])
    wlinks.new(ramp.outputs['Color'], bg.inputs['Color'])
    wlinks.new(bg.outputs['Background'], out_w.inputs['Surface'])

    # Telephoto studio product camera (minimal distortion, true Arturia slight top-down desk tilt!)
    cam_data = bpy.data.cameras.new("ProductCam")
    cam_data.lens = 150.0
    cam_data.sensor_width = 36.0
    cam_obj = bpy.data.objects.new("ProductCam", cam_data)
    scene.collection.objects.link(cam_obj)
    scene.camera = cam_obj

    # Shadow Catcher Desk Plane at z=0
    bpy.ops.mesh.primitive_plane_add(size=24.0, location=(0.0, 0.0, 0.0))
    sc = bpy.context.active_object
    sc.name = "ShadowCatcher"
    sc.is_shadow_catcher = True
    sc_mat = bpy.data.materials.new("ShadowCatcherMat")
    sc_mat.use_nodes = True
    sc_mat.node_tree.nodes["Principled BSDF"].inputs['Base Color'].default_value = (0.20, 0.20, 0.20, 1.0)
    sc_mat.node_tree.nodes["Principled BSDF"].inputs['Roughness'].default_value = 0.90
    sc.data.materials.append(sc_mat)

    # 4-Point Studio Rig: ONLY KeySoftbox casts shadow (clean single directional cast shadow!)
    def add_area(name, loc, rot_deg, energy, sx, sy, color=(1.0, 1.0, 1.0), cast_shadow=False):
        ld = bpy.data.lights.new(name, type='AREA')
        ld.energy = energy
        ld.shape = 'RECTANGLE'
        ld.size = sx
        ld.size_y = sy
        ld.color = color
        ld.use_shadow = cast_shadow
        lo = bpy.data.objects.new(name, ld)
        lo.location = loc
        lo.rotation_euler = Euler([math.radians(a) for a in rot_deg], 'XYZ')
        scene.collection.objects.link(lo)
        return lo

    # 1. Warm-neutral Top-Left Main Studio Softbox (casts crisp soft studio shadow downward-right!)
    add_area("KeySoftbox",    (-3.2,  3.6, 7.6), ( 22, -20, 0), 215.0, 4.4, 3.6, (1.00, 0.99, 0.96), cast_shadow=True)
    # 2. High Bright Overhead Specular Strip (sculpts aluminum chamfers, glass LED caustics & bakelite edges!)
    add_area("OverheadStrip", ( 0.0,  2.6, 8.8), ( 14,   0, 0),  85.0, 6.2, 1.8, (0.98, 0.99, 1.00), cast_shadow=False)
    # 3. Cool Right Fill Card + Left Rim Fill (reveals brushed silver aluminum & flute relief!)
    add_area("FillRight",     ( 5.4, -0.8, 4.6), (-10,  46, 0),  92.0, 4.5, 4.5, (0.86, 0.92, 1.00), cast_shadow=False)
    add_area("FillLeft",      (-5.4, -1.0, 4.2), (-10, -48, 0),  62.0, 4.2, 4.2, (0.94, 0.96, 1.00), cast_shadow=False)
    # 4. Warm Front Rim Bounce (separates lower edge of black knobs/faders from dark faceplates!)
    add_area("FrontBounce",   ( 0.0, -5.8, 2.8), (-62,   0, 0),  56.0, 5.5, 2.2, (1.00, 0.96, 0.90), cast_shadow=False)

    return scene, cam_obj

def aim_camera(cam_obj, dist=8.8, tilt_deg=11.0, target=(0.0, 0.0, 0.35)):
    rad = math.radians(tilt_deg)
    ty = target[1] - math.sin(rad) * dist
    tz = target[2] + math.cos(rad) * dist
    cam_obj.location = Vector((target[0], ty, tz))
    direction = Vector(target) - cam_obj.location
    cam_obj.rotation_euler = direction.to_track_quat('-Z', 'Y').to_euler()

def clear_subjects():
    keep = {'ProductCam', 'ShadowCatcher', 'KeySoftbox', 'OverheadStrip', 'FillRight', 'FillLeft', 'FrontBounce'}
    for obj in list(bpy.data.objects):
        if obj.name not in keep:
            bpy.data.objects.remove(obj, do_unlink=True)
    for m in list(bpy.data.meshes):
        if m.users == 0:
            bpy.data.meshes.remove(m)
    for mat in list(bpy.data.materials):
        if mat.users == 0 and mat.name != "ShadowCatcherMat":
            bpy.data.materials.remove(mat)

# ----------------------------------------------------------------------------
# 2. Physically Plausible Guitar/Synth Hardware Materials (Cycles Principled BSDF)
# ----------------------------------------------------------------------------
def make_plastic_mat(name, base_rgb, roughness=0.28, coat=0.25, grain_scale=38.0, grain_strength=0.025, subtle_emit=0.0):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    nodes, links = nt.nodes, nt.links
    bsdf = nodes.get("Principled BSDF")
    bsdf.inputs['Base Color'].default_value = (*base_rgb, 1.0)
    bsdf.inputs['Roughness'].default_value = roughness
    bsdf.inputs['Specular IOR Level'].default_value = 0.55
    bsdf.inputs['Coat Weight'].default_value = coat
    bsdf.inputs['Coat Roughness'].default_value = max(0.04, roughness * 0.35)
    if subtle_emit > 0.0:
        bsdf.inputs['Emission Color'].default_value = (*base_rgb, 1.0)
        bsdf.inputs['Emission Strength'].default_value = subtle_emit
    if grain_strength > 0.0:
        texc = nodes.new('ShaderNodeTexCoord')
        noise = nodes.new('ShaderNodeTexNoise')
        noise.inputs['Scale'].default_value = grain_scale
        noise.inputs['Detail'].default_value = 6.0
        bump = nodes.new('ShaderNodeBump')
        bump.inputs['Strength'].default_value = grain_strength
        bump.inputs['Distance'].default_value = 0.008
        links.new(texc.outputs['Object'], noise.inputs['Vector'])
        links.new(noise.outputs['Fac'], bump.inputs['Height'])
        links.new(bump.outputs['Normal'], bsdf.inputs['Normal'])
    return mat

def make_spun_metal_mat(name, base_rgb, roughness=0.20, aniso=0.86, metallic=0.97, radial=True, brush_scale=120.0):
    """CNC Lathe-Turned Radial Spun Aluminum / Brushed Chrome / Anodized Metal!"""
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    nodes, links = nt.nodes, nt.links
    bsdf = nodes.get("Principled BSDF")
    bsdf.inputs['Base Color'].default_value = (*base_rgb, 1.0)
    bsdf.inputs['Metallic'].default_value = metallic
    bsdf.inputs['Roughness'].default_value = roughness
    bsdf.inputs['Anisotropic'].default_value = aniso
    bsdf.inputs['Anisotropic Rotation'].default_value = 0.25 if radial else 0.0
    if radial:
        tang = nodes.new('ShaderNodeTangent')
        tang.direction_type = 'RADIAL'
        tang.axis = 'Z'
        links.new(tang.outputs['Tangent'], bsdf.inputs['Tangent'])
        # Subtle concentric CNC lathe micro-grooves!
        texc = nodes.new('ShaderNodeTexCoord')
        vec_len = nodes.new('ShaderNodeVectorMath')
        vec_len.operation = 'LENGTH'
        sep = nodes.new('ShaderNodeSeparateXYZ')
        comb = nodes.new('ShaderNodeCombineXYZ')
        wave = nodes.new('ShaderNodeTexWave')
        wave.wave_type = 'BANDS'
        wave.bands_direction = 'X'
        wave.inputs['Scale'].default_value = brush_scale
        wave.inputs['Distortion'].default_value = 0.2
        bump = nodes.new('ShaderNodeBump')
        bump.inputs['Strength'].default_value = 0.022
        bump.inputs['Distance'].default_value = 0.004
        links.new(texc.outputs['Object'], sep.inputs['Vector'])
        links.new(sep.outputs['X'], comb.inputs['X'])
        links.new(sep.outputs['Y'], comb.inputs['Y'])
        links.new(comb.outputs['Vector'], vec_len.inputs[0])
        comb2 = nodes.new('ShaderNodeCombineXYZ')
        links.new(vec_len.outputs['Value'], comb2.inputs['X'])
        links.new(comb2.outputs['Vector'], wave.inputs['Vector'])
        links.new(wave.outputs['Fac'], bump.inputs['Height'])
        links.new(bump.outputs['Normal'], bsdf.inputs['Normal'])
    else:
        texc = nodes.new('ShaderNodeTexCoord')
        mp = nodes.new('ShaderNodeMapping')
        mp.inputs['Scale'].default_value = (1.0, 28.0, 1.0)
        noise = nodes.new('ShaderNodeTexNoise')
        noise.inputs['Scale'].default_value = 20.0
        noise.inputs['Detail'].default_value = 8.0
        bump = nodes.new('ShaderNodeBump')
        bump.inputs['Strength'].default_value = 0.025
        bump.inputs['Distance'].default_value = 0.005
        links.new(texc.outputs['Object'], mp.inputs['Vector'])
        links.new(mp.outputs['Vector'], noise.inputs['Vector'])
        links.new(noise.outputs['Fac'], bump.inputs['Height'])
        links.new(bump.outputs['Normal'], bsdf.inputs['Normal'])
    return mat

def make_led_glass_mat(name, base_rgb, is_lit=False, emit_rgb=None, emit_strength=2.2):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    nodes, links = nt.nodes, nt.links
    bsdf = nodes.get("Principled BSDF")
    bsdf.inputs['Base Color'].default_value = (*base_rgb, 1.0)
    bsdf.inputs['Roughness'].default_value = 0.07
    bsdf.inputs['IOR'].default_value = 1.52
    bsdf.inputs['Transmission Weight'].default_value = 0.55 if not is_lit else 0.35
    bsdf.inputs['Coat Weight'].default_value = 1.0
    bsdf.inputs['Coat Roughness'].default_value = 0.03
    if is_lit and emit_rgb is not None:
        bsdf.inputs['Emission Color'].default_value = (*emit_rgb, 1.0)
        bsdf.inputs['Emission Strength'].default_value = emit_strength
    return mat

# ----------------------------------------------------------------------------
# 3. 3D Hardware Geometry Builders (True Fluted Knobs, Saddle Faders, LEDs, Jacks!)
# ----------------------------------------------------------------------------
def build_fluted_skirt(name, r_base, r_top, height, n_flutes, flute_depth, flute_sharp=2.2,
                       bevel_top=0.06, mat=None, parent=None, z_base=0.0):
    """Builds a 100% pure-quad injection-molded fluted/knurled bakelite or aluminum knob skirt."""
    bm = bmesh.new()
    n_ang = max(72, n_flutes * 10)
    # Vertical profile stations: (t_z, r_scale, flute_weight)
    profile = [
        (0.00, 1.00, 0.15),
        (0.06, 1.00, 0.75),
        (0.18, 0.98, 1.00),
        (0.76, 0.91, 1.00),
        (0.88, 0.89, 0.70),
        (0.95, 0.85, 0.25),
        (1.00, 0.81, 0.00),
    ]
    rings = []
    for tz, rsc, fw in profile:
        z = z_base + tz * height
        r_mid = r_base + (r_top - r_base) * tz
        ring = []
        for i in range(n_ang):
            ang = (i / n_ang) * math.tau
            if n_flutes > 0:
                # Smooth concave scalloped flute or sharp knurl wave!
                wave = 0.5 + 0.5 * math.cos(ang * n_flutes)
                scallop = -(1.0 - (wave ** flute_sharp)) * flute_depth * fw
            else:
                scallop = 0.0
            r = r_mid * rsc + scallop
            ring.append(bm.verts.new((math.sin(ang) * r, math.cos(ang) * r, z)))
        rings.append(ring)

    # Connect skirt wall quads
    for k in range(len(rings) - 1):
        r0, r1 = rings[k], rings[k + 1]
        for i in range(n_ang):
            ni = (i + 1) % n_ang
            bm.faces.new((r0[i], r0[ni], r1[ni], r1[i]))

    # Cap top & bottom cleanly with center fan
    v_top = bm.verts.new((0.0, 0.0, z_base + height))
    v_bot = bm.verts.new((0.0, 0.0, z_base))
    for i in range(n_ang):
        ni = (i + 1) % n_ang
        bm.faces.new((rings[-1][i], rings[-1][ni], v_top))
        bm.faces.new((rings[0][ni], rings[0][i], v_bot))

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    for p in obj.data.polygons:
        p.use_smooth = True
    if mat:
        obj.data.materials.append(mat)
    if parent:
        obj.parent = parent
    return obj

def build_beveled_cap(name, radius, height, z_base, bevel_w=0.055, dome=0.02, mat=None, parent=None):
    """Pure-quad CNC lathe-turned circular top cap with precision shoulder bevel & subtle conical crown."""
    bm = bmesh.new()
    n_ang = 72
    profile = [
        (0.00, 1.00, 0.00),
        (0.70, 0.99, 0.00),
        (0.84, 0.97, 0.00),
        (0.93, 0.93, 0.00),
        (0.98, 0.87, 0.00),
        (1.00, 0.80, 0.00),
        (1.00, 0.50, dome * 0.55),
        (1.00, 0.22, dome * 0.88),
    ]
    rings = []
    for tz, rsc, dz in profile:
        z = z_base + tz * height + dz
        r = radius * rsc
        ring = []
        for i in range(n_ang):
            ang = (i / n_ang) * math.tau
            ring.append(bm.verts.new((math.sin(ang) * r, math.cos(ang) * r, z)))
        rings.append(ring)

    for k in range(len(rings) - 1):
        r0, r1 = rings[k], rings[k + 1]
        for i in range(n_ang):
            ni = (i + 1) % n_ang
            bm.faces.new((r0[i], r0[ni], r1[ni], r1[i]))

    v_top = bm.verts.new((0.0, 0.0, z_base + height + dome))
    v_bot = bm.verts.new((0.0, 0.0, z_base))
    for i in range(n_ang):
        ni = (i + 1) % n_ang
        bm.faces.new((rings[-1][i], rings[-1][ni], v_top))
        bm.faces.new((rings[0][ni], rings[0][i], v_bot))

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    for p in obj.data.polygons:
        p.use_smooth = True
    if mat:
        obj.data.materials.append(mat)
    if parent:
        obj.parent = parent
    return obj

def add_pointer_bar(name, y_start, y_end, width, z_top, thickness, mat, parent, taper_front=False):
    """Adds a crisp physical inlaid 3D pointer indicator bar along +Y (12-o'clock at rot_z=0)."""
    bm = bmesh.new()
    length = y_end - y_start
    cy = 0.5 * (y_start + y_end)
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        w = width * (0.75 if (taper_front and v.co.y > 0) else 1.0)
        v.co.x *= w
        v.co.y = cy + v.co.y * length
        v.co.z = z_top - thickness * 0.5 + (v.co.z + 0.5) * thickness
    bmesh.ops.bevel(bm, geom=bm.edges[:], offset=min(0.015, width * 0.22), segments=2, affect='EDGES', clamp_overlap=True)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    for p in obj.data.polygons:
        p.use_smooth = True
    obj.data.materials.append(mat)
    obj.parent = parent
    return obj

# --- Individual Knob Family Builders (all return root pivot Empty centered at (0,0,0)!) ---
def build_knob_moog():
    """Minimoog / Moog System 55: 10-flute glossy black bakelite skirt + spun silver aluminum cap + crisp ivory pointer!"""
    root = bpy.data.objects.new("KnobRoot", None)
    bpy.context.scene.collection.objects.link(root)

    bakelite = make_plastic_mat("MoogBakelite", (0.045, 0.048, 0.056), roughness=0.20, coat=0.55, grain_scale=50.0, grain_strength=0.012)
    silver   = make_spun_metal_mat("MoogSilver", (0.84, 0.87, 0.91), roughness=0.18, aniso=0.88, radial=True, brush_scale=130.0)
    ivory    = make_plastic_mat("MoogPtr", (0.98, 0.97, 0.94), roughness=0.18, coat=0.30, grain_strength=0.0, subtle_emit=0.08)
    dark_in  = make_plastic_mat("MoogGroove", (0.02, 0.022, 0.026), roughness=0.45, grain_strength=0.0)

    # Lower chamfered base skirt
    build_beveled_cap("MoogBaseRing", 1.12, 0.16, 0.01, dome=0.0, mat=bakelite, parent=root)
    # 10-flute scalloped bakelite body
    build_fluted_skirt("MoogBody", 1.06, 0.88, 0.82, n_flutes=10, flute_depth=0.105, flute_sharp=1.8, mat=bakelite, parent=root, z_base=0.10)
    # CNC spun-aluminum top insert
    build_beveled_cap("MoogSilverCap", 0.68, 0.14, 0.84, dome=0.035, mat=silver, parent=root)
    # Flush pointer line on silver cap + crisp white pointer inlay flush on top skirt bevel!
    add_pointer_bar("MoogCapLine",  0.14, 0.62, 0.072, 0.985, 0.035, dark_in, root)
    add_pointer_bar("MoogSkirtPtr", 0.60, 0.82, 0.095, 0.935, 0.070, ivory, root)
    return root

def build_knob_oberheim():
    """Oberheim OB-Xa / ARP 2600: Deep 12-flute matte-black tall barrel + flat spun-silver crown + bold ivory pointer!"""
    root = bpy.data.objects.new("KnobRoot", None)
    bpy.context.scene.collection.objects.link(root)

    matte_blk = make_plastic_mat("ObBlack", (0.055, 0.058, 0.066), roughness=0.30, coat=0.28, grain_scale=42.0, grain_strength=0.02)
    silver    = make_spun_metal_mat("ObSilver", (0.82, 0.85, 0.89), roughness=0.20, aniso=0.84, radial=True, brush_scale=110.0)
    dark_ptr  = make_plastic_mat("ObPtr", (0.04, 0.044, 0.052), roughness=0.30, coat=0.20, grain_strength=0.0)
    ivory_tip = make_plastic_mat("ObTip", (0.98, 0.98, 0.96), roughness=0.18, coat=0.30, grain_strength=0.0, subtle_emit=0.08)

    build_fluted_skirt("ObBody", 1.08, 0.94, 0.92, n_flutes=12, flute_depth=0.085, flute_sharp=2.4, mat=matte_blk, parent=root, z_base=0.01)
    build_beveled_cap("ObCap", 0.72, 0.11, 0.86, dome=0.015, mat=silver, parent=root)
    add_pointer_bar("ObPtr", 0.12, 0.66, 0.082, 0.975, 0.038, dark_ptr, root)
    add_pointer_bar("ObTip", 0.65, 0.84, 0.095, 0.945, 0.055, ivory_tip, root)
    return root

def build_knob_korg():
    """Korg MS-20 / Jupiter-8 / CS-80 / DX7 / M1 / PPG: Glossy 8-flute black bakelite + dark chrome collar + satin black dome + sharp white pointer!"""
    root = bpy.data.objects.new("KnobRoot", None)
    bpy.context.scene.collection.objects.link(root)

    gloss_blk = make_plastic_mat("KorgBlk", (0.050, 0.054, 0.062), roughness=0.22, coat=0.52, grain_scale=45.0, grain_strength=0.015)
    dark_chr  = make_spun_metal_mat("KorgRing", (0.38, 0.42, 0.48), roughness=0.18, aniso=0.78, radial=True)
    white_ptr = make_plastic_mat("KorgPtr", (0.98, 0.98, 0.97), roughness=0.16, coat=0.35, grain_strength=0.0, subtle_emit=0.10)

    build_fluted_skirt("KorgBody", 1.08, 0.90, 0.82, n_flutes=8, flute_depth=0.08, flute_sharp=2.0, mat=gloss_blk, parent=root, z_base=0.01)
    build_beveled_cap("KorgChromeRing", 0.75, 0.09, 0.78, dome=0.0, mat=dark_chr, parent=root)
    build_beveled_cap("KorgTopDome", 0.67, 0.12, 0.83, dome=0.045, mat=gloss_blk, parent=root)
    add_pointer_bar("KorgPtr", 0.08, 0.76, 0.088, 0.975, 0.045, white_ptr, root)
    return root

def build_knob_prophet(white_cap=False):
    """Sequential Prophet-5: Fine-knurled matte-black Davies skirt + satin gunmetal (or pearlescent white) insert + crisp flush pointer!"""
    root = bpy.data.objects.new("KnobRoot", None)
    bpy.context.scene.collection.objects.link(root)

    skirt_blk = make_plastic_mat("P5Skirt", (0.058, 0.062, 0.070), roughness=0.28, coat=0.30, grain_scale=48.0, grain_strength=0.02)
    if white_cap:
        cap_mat = make_plastic_mat("P5WhiteCap", (0.94, 0.93, 0.90), roughness=0.14, coat=0.68, grain_strength=0.008, subtle_emit=0.05)
        ptr_mat = make_plastic_mat("P5BlackPtr", (0.03, 0.032, 0.036), roughness=0.30, grain_strength=0.0)
    else:
        cap_mat = make_plastic_mat("P5DarkCap", (0.125, 0.135, 0.150), roughness=0.25, coat=0.38, grain_scale=52.0, grain_strength=0.015)
        ptr_mat = make_plastic_mat("P5WhitePtr", (0.98, 0.98, 0.97), roughness=0.16, coat=0.35, grain_strength=0.0, subtle_emit=0.10)

    build_fluted_skirt("P5Body", 1.06, 0.90, 0.84, n_flutes=18, flute_depth=0.045, flute_sharp=2.0, mat=skirt_blk, parent=root, z_base=0.01)
    build_beveled_cap("P5Cap", 0.76, 0.13, 0.80, dome=0.032 if white_cap else 0.015, mat=cap_mat, parent=root)
    add_pointer_bar("P5Ptr", 0.08, 0.74, 0.082, 0.950, 0.042, ptr_mat, root)
    return root

def build_knob_tb303(is_bar=False):
    """Roland TB-303: Ribbed brushed-silver aluminum skirt + champagne spun cap (or iconic 3D sculpted diagonal silver wing-bar!)."""
    root = bpy.data.objects.new("KnobRoot", None)
    bpy.context.scene.collection.objects.link(root)

    alu_rib = make_spun_metal_mat("TbSkirt", (0.80, 0.81, 0.78), roughness=0.30, aniso=0.45, metallic=0.72, radial=False)
    alu_cap = make_spun_metal_mat("TbCap",   (0.88, 0.88, 0.85), roughness=0.17, aniso=0.88, metallic=0.92, radial=True, brush_scale=140.0)
    alu_bar = make_spun_metal_mat("TbBarM",  (0.86, 0.86, 0.83), roughness=0.22, aniso=0.60, metallic=0.82, radial=False)
    dark_ln = make_plastic_mat("TbPtr",      (0.04, 0.045, 0.05), roughness=0.32, grain_strength=0.0)

    build_fluted_skirt("TbBody", 1.06, 0.92, 0.78, n_flutes=24, flute_depth=0.035, flute_sharp=1.8, mat=alu_rib, parent=root, z_base=0.01)
    build_beveled_cap("TbTop", 0.80, 0.13, 0.75, dome=0.025, mat=alu_cap, parent=root)

    if is_bar:
        # Authentic Roland TB-303 sculpted raised diagonal silver selector wing-bar seated cleanly inside cap diameter!
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=1.0)
        for v in bm.verts:
            t_z = v.co.z + 0.5  # 0..1
            t_y = v.co.y + 0.5  # 0..1
            w_scale = (0.34 - 0.10 * t_z) * (1.0 - 0.14 * t_y)
            l_scale = 1.66 - 0.18 * t_z
            v.co.x *= w_scale
            v.co.y *= l_scale
            v.co.z = 0.82 + t_z * 0.38
        bmesh.ops.bevel(bm, geom=bm.edges[:], offset=0.036, segments=3, affect='EDGES', clamp_overlap=True)
        mesh = bpy.data.meshes.new("TbWingBar")
        bm.to_mesh(mesh)
        bm.free()
        wing = bpy.data.objects.new("TbWingBar", mesh)
        bpy.context.scene.collection.objects.link(wing)
        for p in wing.data.polygons: p.use_smooth = True
        wing.data.materials.append(alu_bar)
        wing.parent = root
        add_pointer_bar("TbBarTip", 0.44, 0.72, 0.068, 1.205, 0.030, dark_ln, root)
    else:
        add_pointer_bar("TbPtr", 0.10, 0.76, 0.076, 0.900, 0.038, dark_ln, root)
    return root

def build_knob_sh101():
    """Roland SH-101: Compact matte-charcoal cylindrical drum + flush vivid-orange pointer bar!"""
    root = bpy.data.objects.new("KnobRoot", None)
    bpy.context.scene.collection.objects.link(root)

    charcoal = make_plastic_mat("Sh101Body", (0.075, 0.080, 0.090), roughness=0.34, coat=0.22, grain_scale=44.0, grain_strength=0.025)
    orange   = make_plastic_mat("Sh101Org",  (0.98, 0.38, 0.03), roughness=0.20, coat=0.35, grain_strength=0.0, subtle_emit=0.14)

    build_fluted_skirt("Sh101Skirt", 1.02, 0.88, 0.80, n_flutes=20, flute_depth=0.025, flute_sharp=1.8, mat=charcoal, parent=root, z_base=0.01)
    build_beveled_cap("Sh101Cap", 0.80, 0.14, 0.76, dome=0.020, mat=charcoal, parent=root)
    add_pointer_bar("Sh101Ptr", 0.10, 0.76, 0.095, 0.920, 0.042, orange, root)
    return root

def build_knob_polysix():
    """1981 Korg Polysix: Black fluted bakelite skirt + warm vintage cream-ivory cap + flush sharp black pointer!"""
    root = bpy.data.objects.new("KnobRoot", None)
    bpy.context.scene.collection.objects.link(root)

    blk   = make_plastic_mat("P6Blk",   (0.048, 0.050, 0.056), roughness=0.24, coat=0.42, grain_scale=46.0, grain_strength=0.016)
    cream = make_plastic_mat("P6Cream", (0.90, 0.85, 0.70), roughness=0.16, coat=0.62, grain_scale=48.0, grain_strength=0.010, subtle_emit=0.04)
    ink   = make_plastic_mat("P6Ptr",   (0.03, 0.032, 0.036), roughness=0.30, grain_strength=0.0)

    build_fluted_skirt("P6Body", 1.06, 0.90, 0.82, n_flutes=10, flute_depth=0.085, flute_sharp=2.0, mat=blk, parent=root, z_base=0.01)
    build_beveled_cap("P6Cap", 0.74, 0.14, 0.79, dome=0.032, mat=cream, parent=root)
    add_pointer_bar("P6Ptr", 0.08, 0.72, 0.082, 0.950, 0.042, ink, root)
    return root

def build_knob_synclavier():
    """1980 Synclavier II: Oversized CNC-lathed spun brushed-aluminum flywheel + seamless concave machined finger-spinner pocket!"""
    root = bpy.data.objects.new("KnobRoot", None)
    bpy.context.scene.collection.objects.link(root)

    alu     = make_spun_metal_mat("SyncAlu", (0.86, 0.88, 0.91), roughness=0.16, aniso=0.90, radial=True, brush_scale=150.0)
    pocket  = make_spun_metal_mat("SyncPocket", (0.62, 0.66, 0.72), roughness=0.24, aniso=0.72, radial=True, brush_scale=95.0)
    rim_lip = make_spun_metal_mat("SyncRim", (0.92, 0.94, 0.96), roughness=0.12, aniso=0.78, radial=True)

    # Smooth pure-quad lathe-turned aluminum flywheel (zero Boolean artifacts!)
    build_beveled_cap("SyncWheel", 1.18, 0.60, 0.02, dome=0.012, mat=alu, parent=root)

    # Pure-quad concave spherical finger-spinner pocket seated cleanly at +Y (y=0.64)
    bm = bmesh.new()
    n_ang = 48
    rings_def = [
        (0.30, 0.002),
        (0.28, 0.016),
        (0.24, 0.014),
        (0.20, -0.020),
        (0.14, -0.055),
        (0.07, -0.075),
    ]
    rings = []
    for rad_r, dz in rings_def:
        ring = []
        for i in range(n_ang):
            a = (i / n_ang) * math.tau
            ring.append(bm.verts.new((math.sin(a) * rad_r, 0.64 + math.cos(a) * rad_r, 0.630 + dz)))
        rings.append(ring)
    for k in range(len(rings) - 1):
        r0, r1 = rings[k], rings[k + 1]
        for i in range(n_ang):
            ni = (i + 1) % n_ang
            bm.faces.new((r0[i], r0[ni], r1[ni], r1[i]))
    vc = bm.verts.new((0.0, 0.64, 0.630 - 0.082))
    for i in range(n_ang):
        ni = (i + 1) % n_ang
        bm.faces.new((rings[-1][i], rings[-1][ni], vc))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    pm = bpy.data.meshes.new("SyncDimple")
    bm.to_mesh(pm)
    bm.free()
    dobj = bpy.data.objects.new("SyncDimple", pm)
    bpy.context.scene.collection.objects.link(dobj)
    for p in dobj.data.polygons: p.use_smooth = True
    dobj.data.materials.append(pocket)
    dobj.parent = root
    return root

def build_knob_larus_dark():
    """Flagship Larus Modern Studio Knob: Anodized obsidian CNC aluminum knurled barrel + chamfered brushed dark-titanium top cap!"""
    root = bpy.data.objects.new("KnobRoot", None)
    bpy.context.scene.collection.objects.link(root)

    anodized = make_spun_metal_mat("LarusAnod", (0.12, 0.13, 0.16), roughness=0.30, aniso=0.65, metallic=0.88, radial=False)
    top_cap  = make_spun_metal_mat("LarusCap",  (0.18, 0.20, 0.24), roughness=0.22, aniso=0.86, metallic=0.92, radial=True, brush_scale=135.0)
    rim_ring = make_spun_metal_mat("LarusRim",  (0.42, 0.46, 0.52), roughness=0.18, aniso=0.80, metallic=0.95, radial=True)

    build_fluted_skirt("LarusBody", 1.06, 0.94, 0.78, n_flutes=24, flute_depth=0.032, flute_sharp=2.0, mat=anodized, parent=root, z_base=0.01)
    build_beveled_cap("LarusChamfer", 0.84, 0.08, 0.74, dome=0.0, mat=rim_ring, parent=root)
    build_beveled_cap("LarusTop", 0.77, 0.12, 0.79, dome=0.012, mat=top_cap, parent=root)
    return root

# --- Sculpted 3D Console Fader Caps ---
def build_concave_saddle_fader(body_rgb, stripe_rgb, w=1.42, h=1.08, thick=0.58, coat=0.38):
    """Authentic Roland Jupiter-8 / Yamaha CS-80 / ARP sculpted concave finger-saddle fader cap!"""
    bm = bmesh.new()
    segs_y = 28
    verts_top, verts_bot = [], []
    for i in range(segs_y + 1):
        t = (i / segs_y) * 2.0 - 1.0  # -1..+1 along Y
        y = t * (h * 0.5)
        # Deep ergonomic concave valley across center (t=0) rising gracefully to front/back finger ridges!
        z_top = thick - 0.16 * (1.0 - t * t)
        x_t = (w * 0.5) * (0.93 - 0.03 * (1.0 - t * t))
        x_b = w * 0.5
        v_tl = bm.verts.new((-x_t, y, z_top))
        v_tr = bm.verts.new(( x_t, y, z_top))
        v_bl = bm.verts.new((-x_b, y, 0.04))
        v_br = bm.verts.new(( x_b, y, 0.04))
        verts_top.append((v_tl, v_tr))
        verts_bot.append((v_bl, v_br))

    for i in range(segs_y):
        bm.faces.new((verts_top[i][0], verts_top[i][1], verts_top[i+1][1], verts_top[i+1][0]))
        bm.faces.new((verts_bot[i+1][0], verts_bot[i+1][1], verts_bot[i][1], verts_bot[i][0]))
        bm.faces.new((verts_bot[i][0], verts_top[i][0], verts_top[i+1][0], verts_bot[i+1][0]))
        bm.faces.new((verts_top[i][1], verts_bot[i][1], verts_bot[i+1][1], verts_top[i+1][1]))
    bm.faces.new((verts_bot[0][0], verts_bot[0][1], verts_top[0][1], verts_top[0][0]))
    bm.faces.new((verts_top[-1][0], verts_top[-1][1], verts_bot[-1][1], verts_bot[-1][0]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    perim = [e for e in bm.edges if abs(e.verts[0].co.x - e.verts[1].co.x) < 0.01 or abs(abs(e.verts[0].co.y) - h*0.5) < 0.01]
    bmesh.ops.bevel(bm, geom=perim, offset=0.042, segments=4, affect='EDGES', clamp_overlap=True)

    mesh = bpy.data.meshes.new("SaddleFader")
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new("SaddleFader", mesh)
    bpy.context.scene.collection.objects.link(obj)
    for p in obj.data.polygons: p.use_smooth = True
    mat = make_plastic_mat("FaderCap", body_rgb, roughness=0.22, coat=coat, grain_scale=42.0, grain_strength=0.018)
    obj.data.materials.append(mat)

    # Crisp inlaid horizontal center index bar seated cleanly in the concave valley!
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=(0.0, 0.0, thick - 0.152))
    bar = bpy.context.active_object
    bar.scale = (w * 0.86, 0.135, 0.045)
    bpy.ops.object.transform_apply(scale=True)
    bv = bar.modifiers.new("B", 'BEVEL'); bv.width = 0.012; bv.segments = 2
    for p in bar.data.polygons: p.use_smooth = True
    bar.data.materials.append(make_plastic_mat("FaderStripe", stripe_rgb, roughness=0.20, coat=0.35, grain_strength=0.0))
    return obj

def build_sh101_fader(stripe_rgb):
    """Authentic 1982 Roland SH-101 / ARP Odyssey slender vertical matte-black slider cap with vivid center inlay!"""
    return build_concave_saddle_fader((0.065, 0.070, 0.078), stripe_rgb, w=0.96, h=1.34, thick=0.52, coat=0.24)

def build_horiz_arp_fader():
    """Authentic 1978 ARP 2600 horizontal ivory-white sculpted slider cap with dark vertical center bar!"""
    obj = build_concave_saddle_fader((0.88, 0.86, 0.80), (0.06, 0.065, 0.072), w=1.22, h=0.90, thick=0.50, coat=0.50)
    # Rotate 90 deg around Z so valley + stripe run vertically for horizontal slider motion!
    for o in list(bpy.data.objects):
        if o.name in ("SaddleFader", "Cube"):
            o.rotation_euler = Euler((0.0, 0.0, math.radians(90.0)), 'XYZ')
    return obj

# --- Jewel Glass 3D Chrome-Bezel Dome LED ---
def build_jewel_led(base_rgb, emit_rgb, is_lit=False):
    chrome = make_spun_metal_mat("LedChrome", (0.86, 0.88, 0.92), roughness=0.10, aniso=0.65, radial=True)
    dark   = make_plastic_mat("LedSocket", (0.015, 0.015, 0.018), roughness=0.5)

    # Outer beveled chrome cup bezel
    bpy.ops.mesh.primitive_cylinder_add(vertices=48, radius=0.92, depth=0.24, location=(0, 0, 0.12))
    cup = bpy.context.active_object
    bpy.ops.mesh.primitive_cylinder_add(vertices=48, radius=0.68, depth=0.40, location=(0, 0, 0.22))
    hole = bpy.context.active_object
    bm = cup.modifiers.new("H", 'BOOLEAN'); bm.operation = 'DIFFERENCE'; bm.object = hole
    bpy.context.view_layer.objects.active = cup
    bpy.ops.object.modifier_apply(modifier="H")
    bpy.data.objects.remove(hole, do_unlink=True)
    bv = cup.modifiers.new("B", 'BEVEL'); bv.width = 0.05; bv.segments = 3
    for p in cup.data.polygons: p.use_smooth = True
    cup.data.materials.append(chrome)

    # Dark reflector floor
    bpy.ops.mesh.primitive_cylinder_add(vertices=36, radius=0.68, depth=0.04, location=(0, 0, 0.04))
    fl = bpy.context.active_object
    fl.data.materials.append(dark)

    # Convex glass LED jewel dome (saturated AgX emission!)
    bpy.ops.mesh.primitive_uv_sphere_add(segments=40, ring_count=20, radius=0.66, location=(0, 0, 0.18))
    dome = bpy.context.active_object
    dome.scale = (1.0, 1.0, 0.78)
    for p in dome.data.polygons: p.use_smooth = True
    dome.data.materials.append(make_led_glass_mat("LedGlass", base_rgb, is_lit=is_lit, emit_rgb=emit_rgb, emit_strength=1.18))

    # Hot glowing internal die core when LIT
    if is_lit:
        bpy.ops.mesh.primitive_uv_sphere_add(segments=20, ring_count=12, radius=0.22, location=(0, 0, 0.24))
        core = bpy.context.active_object
        c_mat = bpy.data.materials.new("LedCore")
        c_mat.use_nodes = True
        bsdf = c_mat.node_tree.nodes["Principled BSDF"]
        bsdf.inputs['Emission Color'].default_value = (min(1.0, emit_rgb[0]*0.85+0.15), min(1.0, emit_rgb[1]*0.85+0.15), min(1.0, emit_rgb[2]*0.85+0.15), 1.0)
        bsdf.inputs['Emission Strength'].default_value = 3.2
        core.data.materials.append(c_mat)

# --- Machined Metal Screws & 1/4" Switchcraft Patch Jacks ---
def build_phillips_screw():
    steel = make_spun_metal_mat("ScrewSteel", (0.68, 0.71, 0.76), roughness=0.22, aniso=0.75, radial=True)
    slot_m = make_plastic_mat("ScrewSlot", (0.04, 0.045, 0.05), roughness=0.65, grain_strength=0.0)

    # Counterbore shadow rim
    bpy.ops.mesh.primitive_cylinder_add(vertices=48, radius=0.92, depth=0.06, location=(0, 0, 0.03))
    rim = bpy.context.active_object
    rim.data.materials.append(make_plastic_mat("Counterbore", (0.02, 0.022, 0.026), roughness=0.7))

    # Domed pan-head screw body
    head = build_beveled_cap("ScrewHead", 0.84, 0.28, 0.04, dome=0.14, mat=steel)

    # Carve true recessed Phillips cross slot (+ rotated 35 deg like hand-tightened vintage hardware!)
    for ang_deg in (35.0, 125.0):
        bpy.ops.mesh.primitive_cube_add(size=1.0, location=(0, 0, 0.36))
        c = bpy.context.active_object
        c.scale = (0.98, 0.16, 0.24)
        c.rotation_euler = Euler((0, 0, math.radians(ang_deg)), 'XYZ')
        bpy.ops.object.transform_apply(scale=True, rotation=True)
        bm = head.modifiers.new("Cut", 'BOOLEAN'); bm.operation = 'DIFFERENCE'; bm.object = c
        bpy.context.view_layer.objects.active = head
        bpy.ops.object.modifier_apply(modifier="Cut")
        bpy.data.objects.remove(c, do_unlink=True)
    for p in head.data.polygons: p.use_smooth = True

def build_patch_jack(moog_style=False):
    chrome = make_spun_metal_mat("JackChrome", (0.84, 0.86, 0.90) if not moog_style else (0.86, 0.80, 0.65),
                                 roughness=0.14, aniso=0.72, radial=True)
    washer_m = make_spun_metal_mat("JackWasher", (0.64, 0.67, 0.72), roughness=0.26, aniso=0.70, radial=True)
    hole_m   = make_plastic_mat("JackHole", (0.004, 0.004, 0.006), roughness=0.90, coat=0.0)

    # Flat washer base
    bpy.ops.mesh.primitive_cylinder_add(vertices=48, radius=1.05, depth=0.08, location=(0, 0, 0.04))
    w = bpy.context.active_object
    bv = w.modifiers.new("B", 'BEVEL'); bv.width = 0.02; bv.segments = 2
    for p in w.data.polygons: p.use_smooth = True
    w.data.materials.append(washer_m)

    if moog_style:
        # Vintage Moog circular knurled nickel-brass collar ring
        bpy.ops.mesh.primitive_cylinder_add(vertices=48, radius=0.86, depth=0.22, location=(0, 0, 0.18))
        nut = bpy.context.active_object
    else:
        # True 6-sided Switchcraft chrome hex lock-nut!
        bpy.ops.mesh.primitive_cylinder_add(vertices=6, radius=0.92, depth=0.24, location=(0, 0, 0.19))
        nut = bpy.context.active_object
        nut.rotation_euler = Euler((0, 0, math.radians(30.0)), 'XYZ')

    # Bore center jack hole
    bpy.ops.mesh.primitive_cylinder_add(vertices=40, radius=0.52, depth=0.60, location=(0, 0, 0.20))
    bore = bpy.context.active_object
    bm = nut.modifiers.new("Bore", 'BOOLEAN'); bm.operation = 'DIFFERENCE'; bm.object = bore
    bpy.context.view_layer.objects.active = nut
    bpy.ops.object.modifier_apply(modifier="Bore")
    bpy.data.objects.remove(bore, do_unlink=True)
    bv2 = nut.modifiers.new("B", 'BEVEL'); bv2.width = 0.04; bv2.segments = 3
    for p in nut.data.polygons: p.use_smooth = True
    nut.data.materials.append(chrome)

    # Inner threaded sleeve rim + pitch-black center socket cavity
    bpy.ops.mesh.primitive_cylinder_add(vertices=40, radius=0.54, depth=0.30, location=(0, 0, 0.20))
    slv = bpy.context.active_object
    bpy.ops.mesh.primitive_cylinder_add(vertices=40, radius=0.40, depth=0.50, location=(0, 0, 0.22))
    hb = bpy.context.active_object
    bm2 = slv.modifiers.new("H", 'BOOLEAN'); bm2.operation = 'DIFFERENCE'; bm2.object = hb
    bpy.context.view_layer.objects.active = slv
    bpy.ops.object.modifier_apply(modifier="H")
    bpy.data.objects.remove(hb, do_unlink=True)
    slv.data.materials.append(chrome)

    # Pitch-black deep center 1/4" jack socket cavity (sits cleanly ABOVE washer at z=0.15!)
    bpy.ops.mesh.primitive_cylinder_add(vertices=36, radius=0.41, depth=0.22, location=(0, 0, 0.14))
    fl = bpy.context.active_object
    fl.data.materials.append(hole_m)

# ----------------------------------------------------------------------------
# 4. Rendering & Vertical Filmstrip Stitching
# ----------------------------------------------------------------------------
def render_single(scene, cam_obj, filename, res_x, res_y, cam_dist=8.8, tilt_deg=11.0, target=(0.0, 0.0, 0.35)):
    scene.render.resolution_x = res_x
    scene.render.resolution_y = res_y
    aim_camera(cam_obj, dist=cam_dist, tilt_deg=tilt_deg, target=target)
    out_path = os.path.join(OUT_DIR, filename)
    scene.render.filepath = out_path
    bpy.ops.render.render(write_still=True)
    print(f"[RENDERED] {filename} ({res_x}x{res_y})")

def render_knob_filmstrip(scene, cam_obj, base_name, builder_fn, frame_size=112, cam_dist=10.6, tilt_deg=10.5, target=(0.0, -0.05, 0.42)):
    clear_subjects()
    root = builder_fn()
    scene.render.resolution_x = frame_size
    scene.render.resolution_y = frame_size
    aim_camera(cam_obj, dist=cam_dist, tilt_deg=tilt_deg, target=target)

    if PREVIEW_MODE:
        # Render single hero frame at ~10:30 (+45 deg) so pointer, flutes, metal sheen & shadow all read clearly!
        root.rotation_euler = Euler((0.0, 0.0, math.radians(42.0)), 'XYZ')
        out_path = os.path.join(OUT_DIR, f"preview_{base_name}.png")
        scene.render.filepath = out_path
        bpy.ops.render.render(write_still=True)
        print(f"[PREVIEW] preview_{base_name}.png ({frame_size}x{frame_size})")
        return

    # Full 31-frame vertical filmstrip (270 deg clockwise: +135 deg -> -135 deg)
    tmp_path = os.path.join(tempfile.gettempdir(), f"larus_{base_name}_tmp.png")
    strip = np.zeros((KNOB_FRAMES * frame_size, frame_size, 4), dtype=np.float32)

    for i in range(KNOB_FRAMES):
        norm = i / float(KNOB_FRAMES - 1)
        angle_deg = 135.0 - norm * 270.0
        root.rotation_euler = Euler((0.0, 0.0, math.radians(angle_deg)), 'XYZ')
        scene.render.filepath = tmp_path
        bpy.ops.render.render(write_still=True)

        # Load exact raw sRGB pixel values without double gamma conversion!
        img = bpy.data.images.load(tmp_path)
        img.colorspace_settings.name = 'Non-Color'
        px = np.empty(frame_size * frame_size * 4, dtype=np.float32)
        img.pixels.foreach_get(px)
        bpy.data.images.remove(img)
        frame_arr = px.reshape((frame_size, frame_size, 4))
        # Blender image Y=0 is bottom -> place frame 0 at top of final PNG!
        row_start = (KNOB_FRAMES - 1 - i) * frame_size
        strip[row_start : row_start + frame_size, :, :] = frame_arr

    if os.path.exists(tmp_path):
        os.remove(tmp_path)

    out_path = os.path.join(OUT_DIR, f"{base_name}_strip.png")
    out_img = bpy.data.images.new(f"{base_name}_strip", width=frame_size, height=KNOB_FRAMES * frame_size, alpha=True)
    out_img.colorspace_settings.name = 'Non-Color'
    out_img.pixels.foreach_set(strip.ravel())
    out_img.filepath_raw = out_path
    out_img.file_format = 'PNG'
    out_img.save()
    bpy.data.images.remove(out_img)
    print(f"[FILMSTRIP] {base_name}_strip.png ({frame_size}x{KNOB_FRAMES * frame_size}, {KNOB_FRAMES} frames)")

def main():
    scene, cam = setup_studio()

    # 1. All 11 Rotary Knob Families
    knob_specs = [
        ("knob_moog",          build_knob_moog,                             112, 10.6, 10.5, (0.0, -0.05, 0.44)),
        ("knob_oberheim",      build_knob_oberheim,                         112, 10.6, 10.5, (0.0, -0.05, 0.44)),
        ("knob_korg",          build_knob_korg,                             112, 10.6, 10.5, (0.0, -0.05, 0.44)),
        ("knob_prophet_black", lambda: build_knob_prophet(False),           112, 10.6, 10.5, (0.0, -0.05, 0.44)),
        ("knob_prophet_white", lambda: build_knob_prophet(True),            112, 10.6, 10.5, (0.0, -0.05, 0.44)),
        ("knob_tb303",         lambda: build_knob_tb303(False),             112, 10.6, 10.5, (0.0, -0.05, 0.42)),
        ("knob_tb303_bar",     lambda: build_knob_tb303(True),              112, 10.6, 10.5, (0.0, -0.05, 0.48)),
        ("knob_sh101",         build_knob_sh101,                            112, 10.2, 10.5, (0.0, -0.05, 0.42)),
        ("knob_polysix",       build_knob_polysix,                          112, 10.6, 10.5, (0.0, -0.05, 0.44)),
        ("knob_synclavier",    build_knob_synclavier,                       144, 11.2,  9.5, (0.0, -0.04, 0.30)),
        ("knob_larus_dark",    build_knob_larus_dark,                       112, 10.6, 10.5, (0.0, -0.05, 0.42)),
    ]
    for name, fn, sz, dist, tilt, tgt in knob_specs:
        render_knob_filmstrip(scene, cam, name, fn, frame_size=sz, cam_dist=dist, tilt_deg=tilt, target=tgt)

    # 2. All 9 Sculpted 3D Console Fader Caps
    fader_specs = [
        ("fader_saddle_dark.png",    lambda: build_concave_saddle_fader((0.068, 0.074, 0.084), (0.94, 0.95, 0.96)), 96, 80, 7.6),
        ("fader_saddle_white.png",   lambda: build_concave_saddle_fader((0.86,  0.85,  0.80 ), (0.06, 0.06, 0.07)), 96, 80, 7.6),
        ("fader_saddle_green.png",   lambda: build_concave_saddle_fader((0.06,  0.48,  0.22 ), (0.94, 0.95, 0.96)), 96, 80, 7.6),
        ("fader_saddle_red.png",     lambda: build_concave_saddle_fader((0.68,  0.08,  0.09 ), (0.94, 0.95, 0.96)), 96, 80, 7.6),
        ("fader_saddle_yellow.png",  lambda: build_concave_saddle_fader((0.86,  0.66,  0.07 ), (0.08, 0.07, 0.06)), 96, 80, 7.6),
        ("fader_saddle_neutral.png", lambda: build_concave_saddle_fader((0.88,  0.88,  0.88 ), (0.98, 0.98, 0.98)), 96, 80, 7.6),
        ("fader_sh101_orange.png",   lambda: build_sh101_fader((0.96, 0.36, 0.04)),                                 76, 96, 7.6),
        ("fader_sh101_green.png",    lambda: build_sh101_fader((0.10, 0.86, 0.38)),                                 76, 96, 7.6),
        ("fader_horiz_ivory.png",    build_horiz_arp_fader,                                                         76, 96, 7.4),
    ]
    for fname, fn, rx, ry, dist in fader_specs:
        clear_subjects()
        fn()
        render_single(scene, cam, fname, rx, ry, cam_dist=dist, tilt_deg=15.0, target=(0.0, -0.04, 0.24))

    # 3. All 8 Chrome-Bezel Glass Jewel Dome LEDs (4 colors x OFF/ON)
    led_specs = [
        ("red",   (0.28, 0.015, 0.015), (1.00, 0.018, 0.010)),
        ("amber", (0.30, 0.14,  0.015), (1.00, 0.42,  0.015)),
        ("green", (0.015, 0.26, 0.04 ), (0.04, 0.96,  0.14 )),
        ("cyan",  (0.015, 0.18, 0.30 ), (0.04, 0.72,  1.00 )),
    ]
    for cname, base_rgb, emit_rgb in led_specs:
        for st, is_lit in [("off", False), ("on", True)]:
            clear_subjects()
            build_jewel_led(base_rgb, emit_rgb, is_lit=is_lit)
            render_single(scene, cam, f"led_{cname}_{st}.png", 64, 64, cam_dist=8.4, tilt_deg=12.0, target=(0.0, -0.02, 0.22))

    # 4. Machined Metal Screws & 1/4" Patch Jacks
    for fname, fn, rx, ry, dist in [
        ("hw_screw_phillips.png", build_phillips_screw,               64, 64, 8.2),
        ("hw_jack_hex.png",       lambda: build_patch_jack(False),    80, 80, 9.2),
        ("hw_jack_moog.png",      lambda: build_patch_jack(True),     80, 80, 9.2),
    ]:
        clear_subjects()
        fn()
        render_single(scene, cam, fname, rx, ry, cam_dist=dist, tilt_deg=10.0, target=(0.0, -0.02, 0.16))

    print(f"[LARUS HW] DONE! Mode={'PREVIEW' if PREVIEW_MODE else 'PRODUCTION'} -> {OUT_DIR}")

if __name__ == "__main__":
    main()
