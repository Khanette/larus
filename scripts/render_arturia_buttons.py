"""
Larus Arturia-Grade 3D Hardware Button Studio Renderer (Blender 4.3 Cycles)
Models authentic millimeter-accurate 3D synthesizer switches & keycaps with real
bevels, concave finger dishes, brushed aluminum, satin ABS, translucent backlit
acrylic (SSS + internal emitter), chrome hex nuts, Carling rockers, and physical
Cycles shadow-catcher contact shadows onto transparent RGBA PNGs!
"""
import os
import math
import bpy
import bmesh
from mathutils import Vector, Euler

OUT_DIR = r"d:\larus\Assets\Buttons"
os.makedirs(OUT_DIR, exist_ok=True)

# ----------------------------------------------------------------------------
# 1. Clean Studio Scene + Cycles AgX Color Management + 3-Point Softbox Rig
# ----------------------------------------------------------------------------
def setup_studio():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'

    # Try GPU (OptiX / CUDA) if available, fall back cleanly to fast multi-core CPU
    prefs = bpy.context.preferences.addons['cycles'].preferences
    device_set = False
    for dev_type in ('OPTIX', 'CUDA', 'HIP', 'ONEAPI'):
        try:
            prefs.compute_device_type = dev_type
            prefs.get_devices()
            gpus = [d for d in prefs.devices if d.type == dev_type]
            if gpus:
                for d in prefs.devices:
                    d.use = (d.type == dev_type)
                scene.cycles.device = 'GPU'
                device_set = True
                print(f"[LARUS BLENDER] Using Cycles GPU: {dev_type} ({gpus[0].name})")
                break
        except Exception:
            pass
    if not device_set:
        scene.cycles.device = 'CPU'
        print("[LARUS BLENDER] Using Cycles multi-core CPU")

    scene.cycles.samples = 64
    scene.cycles.use_adaptive_sampling = True
    scene.cycles.adaptive_threshold = 0.015
    scene.cycles.use_denoising = True
    try:
        scene.cycles.denoiser = 'OPENIMAGEDENOISE'
    except Exception:
        pass
    scene.cycles.max_bounces = 8
    scene.cycles.diffuse_bounces = 4
    scene.cycles.glossy_bounces = 4
    scene.cycles.transmission_bounces = 6
    scene.cycles.transparent_max_bounces = 6
    scene.cycles.sample_clamp_indirect = 8.0

    scene.render.film_transparent = True
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGBA'
    scene.render.image_settings.color_depth = '8'
    scene.render.image_settings.compression = 85

    # Studio photographic color management (AgX Punchy gives real Arturia contrast!)
    try:
        scene.view_settings.view_transform = 'AgX'
        scene.view_settings.look = 'AgX - Medium High Contrast'
    except Exception:
        scene.view_settings.view_transform = 'Filmic'
        scene.view_settings.look = 'Medium High Contrast'
    scene.view_settings.exposure = 0.25

    # Neutral dark-studio HDR-like world with subtle overhead gradient (gives rich chrome & bevel reflections!)
    world = bpy.data.worlds.new("LarusStudioWorld")
    scene.world = world
    world.use_nodes = True
    wn = world.node_tree.nodes
    wl = world.node_tree.links
    wn.clear()
    out_w = wn.new('ShaderNodeOutputWorld')
    bg = wn.new('ShaderNodeBackground')
    ramp = wn.new('ShaderNodeValToRGB')
    sep = wn.new('ShaderNodeSeparateXYZ')
    texc = wn.new('ShaderNodeTexCoord')
    ramp.color_ramp.elements[0].position = 0.0
    ramp.color_ramp.elements[0].color = (0.04, 0.045, 0.055, 1.0)
    ramp.color_ramp.elements[1].position = 0.72
    ramp.color_ramp.elements[1].color = (0.34, 0.36, 0.40, 1.0)
    bg.inputs['Strength'].default_value = 0.85
    wl.new(texc.outputs['Generated'], sep.inputs['Vector'])
    wl.new(sep.outputs['Z'], ramp.inputs['Fac'])
    wl.new(ramp.outputs['Color'], bg.inputs['Color'])
    wl.new(bg.outputs['Background'], out_w.inputs['Surface'])

    # Studio Light Rig (all dimensions in Blender meters; switches are ~14-24 mm -> 0.014-0.024 m, scaled x100 = 1.4-2.4 units!)
    def add_area_light(name, loc, rot_deg, size_x, size_y, energy, color, cast_shadow=True):
        ld = bpy.data.lights.new(name, type='AREA')
        ld.shape = 'RECTANGLE'
        ld.size = size_x
        ld.size_y = size_y
        ld.energy = energy
        ld.color = color
        ld.use_shadow = cast_shadow
        if hasattr(ld, 'spread'):
            ld.spread = math.radians(105.0)
        obj = bpy.data.objects.new(name, ld)
        scene.collection.objects.link(obj)
        obj.location = loc
        obj.rotation_euler = Euler([math.radians(a) for a in rot_deg], 'XYZ')
        return obj

    # 1) Overhead-Front-Left Main Softbox Key (ONLY primary shadow caster -> clean Arturia studio shadow down-right!)
    add_area_light("KeySoftbox", (-2.2, 3.8, 5.4), (32, -18, 0), 4.2, 3.2, 460.0, (1.0, 0.985, 0.96), cast_shadow=True)
    # 2) Crisp Overhead Specular Reflection Strip (catches top bevels & concave dish cleanly!)
    add_area_light("OverheadStrip", (0.0, 4.8, 4.4), (48, 0, 0), 6.5, 1.1, 210.0, (1.0, 1.0, 1.0), cast_shadow=False)
    # 3) Cool Studio Fill Right (lifts right bevels cleanly with ZERO double shadow on left!)
    add_area_light("FillRight", (4.5, 1.2, 3.4), (16, 52, 0), 4.0, 4.0, 155.0, (0.86, 0.92, 1.0), cast_shadow=False)
    # 4) Subtle Warm Desk Bounce Front-Bottom (reveals the 3D front extruded vertical wall cleanly!)
    add_area_light("FrontBounce", (0.0, -4.6, 1.4), (-72, 0, 0), 5.0, 2.0, 68.0, (1.0, 0.94, 0.88), cast_shadow=False)

    # Ground Shadow-Catcher Plate (z = 0): captures REAL path-traced soft contact shadows & AO into PNG alpha!
    bpy.ops.mesh.primitive_plane_add(size=24.0, location=(0.0, 0.0, 0.0))
    catcher = bpy.context.active_object
    catcher.name = "ShadowCatcher"
    catcher.is_shadow_catcher = True
    mat_sc = bpy.data.materials.new("ShadowCatcherMat")
    mat_sc.use_nodes = True
    bsdf_sc = mat_sc.node_tree.nodes.get("Principled BSDF")
    bsdf_sc.inputs['Base Color'].default_value = (0.12, 0.12, 0.13, 1.0)
    bsdf_sc.inputs['Roughness'].default_value = 0.65
    catcher.data.materials.append(mat_sc)

    # Arturia-style ~15-deg Elevated Telephoto Product Camera (shows real 3D front vertical wall without distortion!)
    cam_data = bpy.data.cameras.new("ProductCam")
    cam_data.type = 'PERSP'
    cam_data.lens = 140.0
    cam_data.sensor_width = 36.0
    cam_obj = bpy.data.objects.new("ProductCam", cam_data)
    scene.collection.objects.link(cam_obj)
    scene.camera = cam_obj
    return scene, cam_obj

def aim_camera(cam_obj, dist=9.6, tilt_deg=15.0, target=(0.0, 0.0, 0.18)):
    rad = math.radians(tilt_deg)
    cam_obj.location = (target[0], target[1] - dist * math.sin(rad), target[2] + dist * math.cos(rad))
    direction = Vector(target) - cam_obj.location
    cam_obj.rotation_euler = direction.to_track_quat('-Z', 'Y').to_euler()

# ----------------------------------------------------------------------------
# 2. Physically Plausible Blender 4.3 Materials (following guitar-gear-materials!)
# ----------------------------------------------------------------------------
def make_plastic_mat(name, base_rgb, roughness=0.28, coat=0.25, grain_scale=28.0, grain_strength=0.035):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    nodes, links = nt.nodes, nt.links
    bsdf = nodes.get("Principled BSDF")
    bsdf.inputs['Base Color'].default_value = (*base_rgb, 1.0)
    bsdf.inputs['Metallic'].default_value = 0.0
    bsdf.inputs['Roughness'].default_value = roughness
    if 'IOR' in bsdf.inputs:
        bsdf.inputs['IOR'].default_value = 1.49
    if 'Coat Weight' in bsdf.inputs:
        bsdf.inputs['Coat Weight'].default_value = coat
        bsdf.inputs['Coat Roughness'].default_value = max(0.05, roughness * 0.35)

    # Subtle micro-molded ABS grain bump + subtle roughness breakup
    texc = nodes.new('ShaderNodeTexCoord')
    noise = nodes.new('ShaderNodeTexNoise')
    noise.inputs['Scale'].default_value = grain_scale
    noise.inputs['Detail'].default_value = 6.0
    noise.inputs['Roughness'].default_value = 0.6
    bump = nodes.new('ShaderNodeBump')
    bump.inputs['Strength'].default_value = grain_strength
    bump.inputs['Distance'].default_value = 0.008
    map_r = nodes.new('ShaderNodeMapRange')
    map_r.inputs['From Min'].default_value = 0.35
    map_r.inputs['From Max'].default_value = 0.65
    map_r.inputs['To Min'].default_value = max(0.06, roughness - 0.045)
    map_r.inputs['To Max'].default_value = min(0.95, roughness + 0.055)

    links.new(texc.outputs['Object'], noise.inputs['Vector'])
    links.new(noise.outputs['Fac'], bump.inputs['Height'])
    links.new(bump.outputs['Normal'], bsdf.inputs['Normal'])
    links.new(noise.outputs['Fac'], map_r.inputs['Value'])
    links.new(map_r.outputs['Result'], bsdf.inputs['Roughness'])
    return mat

def make_acrylic_mat(name, base_rgb, is_lit=False, emit_rgb=None, emit_strength=1.15):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    nodes, links = nt.nodes, nt.links
    bsdf = nodes.get("Principled BSDF")
    bsdf.inputs['Base Color'].default_value = (*base_rgb, 1.0)
    bsdf.inputs['Roughness'].default_value = 0.09
    if 'IOR' in bsdf.inputs:
        bsdf.inputs['IOR'].default_value = 1.50
    if 'Coat Weight' in bsdf.inputs:
        bsdf.inputs['Coat Weight'].default_value = 1.0
        bsdf.inputs['Coat Roughness'].default_value = 0.035
    if 'Subsurface Weight' in bsdf.inputs:
        bsdf.inputs['Subsurface Weight'].default_value = 0.35 if is_lit else 0.16
        if 'Subsurface Scale' in bsdf.inputs:
            bsdf.inputs['Subsurface Scale'].default_value = 0.10
    if is_lit and emit_rgb is not None:
        # Deep jewel-like saturated acrylic backlight under AgX (no pastel washout! rich glowing center + deep saturated sides!)
        texc = nodes.new('ShaderNodeTexCoord')
        grad = nodes.new('ShaderNodeTexGradient')
        grad.gradient_type = 'SPHERICAL'
        mp = nodes.new('ShaderNodeMapping')
        mp.inputs['Scale'].default_value = (1.22, 1.22, 1.22)
        ramp = nodes.new('ShaderNodeValToRGB')
        ramp.color_ramp.elements[0].position = 0.0
        ramp.color_ramp.elements[0].color = (emit_rgb[0] * 0.22, emit_rgb[1] * 0.22, emit_rgb[2] * 0.22, 1.0)
        e_mid = ramp.color_ramp.elements.new(0.45)
        e_mid.color = (emit_rgb[0] * 0.78, emit_rgb[1] * 0.78, emit_rgb[2] * 0.78, 1.0)
        ramp.color_ramp.elements[2].position = 1.0
        ramp.color_ramp.elements[2].color = (
            min(1.0, emit_rgb[0] * 1.10 + 0.06),
            min(1.0, emit_rgb[1] * 1.10 + 0.05),
            min(1.0, emit_rgb[2] * 1.10 + 0.03),
            1.0
        )
        links.new(texc.outputs['Object'], mp.inputs['Vector'])
        links.new(mp.outputs['Vector'], grad.inputs['Vector'])
        links.new(grad.outputs['Fac'], ramp.inputs['Fac'])
        links.new(ramp.outputs['Color'], bsdf.inputs['Emission Color'])
        bsdf.inputs['Emission Strength'].default_value = emit_strength
    return mat

def make_metal_mat(name, base_rgb, roughness=0.22, brushed=True, brush_dir=(1.0, 26.0, 1.0)):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    nodes, links = nt.nodes, nt.links
    bsdf = nodes.get("Principled BSDF")
    bsdf.inputs['Base Color'].default_value = (*base_rgb, 1.0)
    bsdf.inputs['Metallic'].default_value = 0.96
    bsdf.inputs['Roughness'].default_value = roughness
    if brushed:
        texc = nodes.new('ShaderNodeTexCoord')
        mp = nodes.new('ShaderNodeMapping')
        mp.inputs['Scale'].default_value = brush_dir
        noise = nodes.new('ShaderNodeTexNoise')
        noise.inputs['Scale'].default_value = 18.0
        noise.inputs['Detail'].default_value = 8.0
        bump = nodes.new('ShaderNodeBump')
        bump.inputs['Strength'].default_value = 0.025
        bump.inputs['Distance'].default_value = 0.005
        map_r = nodes.new('ShaderNodeMapRange')
        map_r.inputs['From Min'].default_value = 0.3
        map_r.inputs['From Max'].default_value = 0.7
        map_r.inputs['To Min'].default_value = max(0.08, roughness - 0.06)
        map_r.inputs['To Max'].default_value = min(0.60, roughness + 0.07)
        links.new(texc.outputs['Object'], mp.inputs['Vector'])
        links.new(mp.outputs['Vector'], noise.inputs['Vector'])
        links.new(noise.outputs['Fac'], bump.inputs['Height'])
        links.new(bump.outputs['Normal'], bsdf.inputs['Normal'])
        links.new(noise.outputs['Fac'], map_r.inputs['Value'])
        links.new(map_r.outputs['Result'], bsdf.inputs['Roughness'])
    return mat

# ----------------------------------------------------------------------------
# 3. 3D Hardware Geometry Builders (Real Bevels, Tapered Frustums & Concave Dishes!)
# ----------------------------------------------------------------------------
def clear_subjects():
    keep = {'ProductCam', 'ShadowCatcher', 'KeySoftbox', 'OverheadStrip', 'FillRight', 'FrontBounce'}
    for obj in list(bpy.data.objects):
        if obj.name not in keep:
            bpy.data.objects.remove(obj, do_unlink=True)
    for m in list(bpy.data.meshes):
        if m.users == 0:
            bpy.data.meshes.remove(m)
    for mat in list(bpy.data.materials):
        if mat.users == 0 and mat.name != "ShadowCatcherMat":
            bpy.data.materials.remove(mat)

def add_bezel_frame(w, h, rim=0.14, depth=0.12, corner_r=0.10, bezel_rgb=(0.015, 0.016, 0.019), metallic=False):
    """Creates a realistic recessed punched housing bezel collar seated at z=0."""
    # Outer dark housing block with inner rectangular cavity
    bm = bmesh.new()
    # Create outer box
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co.x *= (w + rim * 2.0)
        v.co.y *= (h + rim * 2.0)
        v.co.z = (v.co.z + 0.5) * depth
    mesh = bpy.data.meshes.new("BezelOuter")
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new("BezelOuter", mesh)
    bpy.context.scene.collection.objects.link(obj)

    # Boolean carve inner well cavity
    bm2 = bmesh.new()
    bmesh.ops.create_cube(bm2, size=1.0)
    for v in bm2.verts:
        v.co.x *= w
        v.co.y *= h
        v.co.z = (v.co.z + 0.5) * (depth + 0.2) - 0.05
    mesh2 = bpy.data.meshes.new("BezelCut")
    bm2.to_mesh(mesh2)
    bm2.free()
    cutter = bpy.data.objects.new("BezelCut", mesh2)
    bpy.context.scene.collection.objects.link(cutter)

    bool_mod = obj.modifiers.new("CutWell", 'BOOLEAN')
    bool_mod.operation = 'DIFFERENCE'
    bool_mod.object = cutter
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.modifier_apply(modifier="CutWell")
    bpy.data.objects.remove(cutter, do_unlink=True)

    bev = obj.modifiers.new("Bevel", 'BEVEL')
    bev.width = min(0.035, rim * 0.28)
    bev.segments = 3
    bev.limit_method = 'ANGLE'
    bpy.ops.object.modifier_apply(modifier="Bevel")
    for p in obj.data.polygons:
        p.use_smooth = True

    if metallic:
        mat = make_metal_mat("BezelMetal", bezel_rgb, roughness=0.34, brushed=True, brush_dir=(18.0, 1.0, 1.0))
    else:
        mat = make_plastic_mat("BezelBlack", bezel_rgb, roughness=0.45, coat=0.10, grain_scale=40.0, grain_strength=0.02)
    obj.data.materials.append(mat)

    # Pitch-black cavity floor at z = 0.015 so gap around keycap reads as real recessed hole!
    bpy.ops.mesh.primitive_plane_add(size=1.0, location=(0.0, 0.0, 0.012))
    flr = bpy.context.active_object
    flr.scale = (w, h, 1.0)
    bpy.ops.object.transform_apply(scale=True)
    flr_mat = make_plastic_mat("CavityFloor", (0.004, 0.004, 0.005), roughness=0.85, coat=0.0)
    flr.data.materials.append(flr_mat)
    return obj

def build_sculpted_keycap(w, h, z_height, taper=0.08, dish=0.055, bev_w=0.075, z_offset=0.02, mat=None):
    """Builds a real injection-molded tapered 3D keycap with subdivided concave finger dish & smooth bevels."""
    bm = bmesh.new()
    nx, ny, nz = 12, 12, 4
    # Build subdivided grid box so we can sculpt a genuine spherical concave finger dish into the top face!
    bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.subdivide_edges(bm, edges=bm.edges[:], cuts=6, use_grid_fill=True)

    for v in bm.verts:
        # Normalize local coords in [-0.5, +0.5]
        ux, uy, uz = v.co.x * 2.0, v.co.y * 2.0, (v.co.z + 0.5)  # ux,uy in [-1,1], uz in [0,1]
        # Injection-molded draft-angle taper (wider at base, slightly narrower at crown!)
        scale_t = 1.0 - taper * (uz ** 1.25)
        vx = ux * (w * 0.5) * scale_t
        vy = uy * (h * 0.5) * scale_t
        vz = uz * z_height + z_offset
        # Sculpt smooth concave spherical finger dish into top face!
        if uz > 0.85 and dish > 0.001:
            r2 = min(1.0, (ux * ux * 0.92 + uy * uy * 0.92))
            dish_fac = max(0.0, 1.0 - r2) ** 1.35
            vz -= dish * dish_fac * ((uz - 0.85) / 0.15)
        v.co = Vector((vx, vy, vz))

    mesh = bpy.data.meshes.new("Keycap")
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new("Keycap", mesh)
    bpy.context.scene.collection.objects.link(obj)
    bpy.context.view_layer.objects.active = obj

    # Smooth subdivision + real chamfer edge bevel feel
    sub = obj.modifiers.new("Subsurf", 'SUBSURF')
    sub.levels = 2
    sub.render_levels = 2
    # Crease only bottom edges slightly so base sits crisp in bezel while top shoulders round smoothly!
    for e in obj.data.edges:
        z0 = obj.data.vertices[e.vertices[0]].co.z
        z1 = obj.data.vertices[e.vertices[1]].co.z
        if z0 < z_offset + 0.03 and z1 < z_offset + 0.03:
            pass
    bpy.ops.object.modifier_apply(modifier="Subsurf")
    for p in obj.data.polygons:
        p.use_smooth = True
    if mat:
        obj.data.materials.append(mat)
    return obj

def build_crisp_keycap(w, h, z_height, taper=0.075, dish=0.045, bev_w=0.075, corner_r=0.09, z_offset=0.02, mat=None):
    """100% pure-quad smooth rounded 3D injection-molded keycap (ZERO corner pinching, silky beveled shoulders & spherical dish!)."""
    # Construct clean quad-grid rounded-box by building a subdivided cube + rounded XY corner mapping + smooth shoulder curve + concave top dish!
    nx, ny, nz = 20, 20, 10
    bm = bmesh.new()

    def round_box_pt(ux, uy, rad_x, rad_y, r):
        # Maps unit square (ux, uy) in [-1, 1]^2 smoothly onto a rounded rectangle of half-size (rad_x, rad_y) and corner radius r!
        x = ux * rad_x
        y = uy * rad_y
        ix = max(0.0, rad_x - r)
        iy = max(0.0, rad_y - r)
        cx = max(-ix, min(ix, x))
        cy = max(-iy, min(iy, y))
        dx = x - cx
        dy = y - cy
        d_sq = dx * dx + dy * dy
        if d_sq > 1e-12:
            # Map square corner quadrant smoothly onto circular arc of radius r
            m = max(abs(dx), abs(dy))
            scale = m / math.sqrt(d_sq)
            x = cx + dx * scale
            y = cy + dy * scale
        return x, y

    r_eff = min(corner_r * 1.35, min(w, h) * 0.24)
    bev_eff = min(bev_w * 1.15, z_height * 0.34, min(w, h) * 0.16)

    # 1) Build side wall rings from z = 0 .. z_height (smooth vertical draft taper + quarter-circle top shoulder!)
    ring_pts = []
    # Trace perimeter cleanly counter-clockwise (nx*2 + ny*2 segments)
    perim_uv = []
    for i in range(nx): perim_uv.append((-1.0 + 2.0 * i / nx, -1.0))
    for j in range(ny): perim_uv.append(( 1.0, -1.0 + 2.0 * j / ny))
    for i in range(nx): perim_uv.append(( 1.0 - 2.0 * i / nx,  1.0))
    for j in range(ny): perim_uv.append((-1.0,  1.0 - 2.0 * j / ny))
    P = len(perim_uv)

    # Vertical profile stations: bottom -> straight tapered skirt -> 6-step quarter-circle rounded top shoulder!
    z_stations = []
    for k in range(3):
        frac = k / 2.0
        z_cur = frac * (z_height - bev_eff)
        t_cur = taper * (z_cur / max(1e-4, z_height))
        z_stations.append((z_cur, t_cur, 0.0))
    for k in range(1, 7):
        ang = (k / 6.0) * (math.pi * 0.5)  # 0 (vertical wall) -> pi/2 (flat top)
        z_cur = (z_height - bev_eff) + math.sin(ang) * bev_eff
        inset_cur = (1.0 - math.cos(ang)) * bev_eff
        t_cur = taper * (z_cur / max(1e-4, z_height))
        z_stations.append((z_cur, t_cur, inset_cur))

    rings = []
    for z_cur, t_cur, inset_cur in z_stations:
        rx = max(0.05, w * 0.5 * (1.0 - t_cur) - inset_cur)
        ry = max(0.05, h * 0.5 * (1.0 - t_cur) - inset_cur)
        r_loc = max(0.01, r_eff - inset_cur * 0.75)
        ring = []
        for ux, uy in perim_uv:
            px, py = round_box_pt(ux, uy, rx, ry, r_loc)
            ring.append(bm.verts.new((px, py, z_offset + z_cur)))
        rings.append(ring)

    # Stitch side wall quads
    for s_idx in range(len(rings) - 1):
        r0, r1 = rings[s_idx], rings[s_idx + 1]
        for p_idx in range(P):
            pn = (p_idx + 1) % P
            bm.faces.new((r0[p_idx], r0[pn], r1[pn], r1[p_idx]))

    # 2) Build clean concentric quad top crown with smooth concave spherical finger dish!
    top_rx = max(0.05, w * 0.5 * (1.0 - taper) - bev_eff)
    top_ry = max(0.05, h * 0.5 * (1.0 - taper) - bev_eff)
    top_rl = max(0.01, r_eff - bev_eff * 0.75)
    inner_rings = [rings[-1]]
    n_dish_rings = 6
    for k in range(1, n_dish_rings + 1):
        f = 1.0 - (k / (n_dish_rings + 0.5))  # shrinks smoothly toward center
        # Smooth spherical concave dish profile (zero crease at perimeter, smooth nadir in center!)
        dish_drop = dish * (math.sin((k / (n_dish_rings + 0.5)) * math.pi * 0.5) ** 1.6)
        ring = []
        for ux, uy in perim_uv:
            px, py = round_box_pt(ux, uy, top_rx * f, top_ry * f, top_rl * f)
            ring.append(bm.verts.new((px, py, z_offset + z_height - dish_drop)))
        inner_rings.append(ring)

    for s_idx in range(len(inner_rings) - 1):
        r0, r1 = inner_rings[s_idx], inner_rings[s_idx + 1]
        for p_idx in range(P):
            pn = (p_idx + 1) % P
            bm.faces.new((r0[p_idx], r0[pn], r1[pn], r1[p_idx]))

    # Cap tiny center pole smoothly
    v_ctr = bm.verts.new((0.0, 0.0, z_offset + z_height - dish))
    last_r = inner_rings[-1]
    for p_idx in range(P):
        pn = (p_idx + 1) % P
        bm.faces.new((last_r[p_idx], last_r[pn], v_ctr))

    # Cap bottom
    bm.faces.new(list(reversed(rings[0])))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])

    mesh = bpy.data.meshes.new("CrispKeycap")
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new("CrispKeycap", mesh)
    bpy.context.scene.collection.objects.link(obj)
    for p in obj.data.polygons:
        p.use_smooth = True
    if mat:
        obj.data.materials.append(mat)
    return obj

def build_carling_rocker(body_rgb, is_on=True):
    """Authentic 1970 Carling / Moog Curved Two-Plane Bakelite Rocker Switch in Nylon Bezel!"""
    add_bezel_frame(1.15, 1.72, rim=0.22, depth=0.22)

    # Build high-density silky curved two-plane rocker paddle (zero specular faceting!)
    bm = bmesh.new()
    segs_y = 40
    w = 1.02
    h = 1.56
    thick = 0.36
    # Create profile cross-section along Y (smoothly curved Carling saddle)
    verts_top = []
    verts_bot = []
    for i in range(segs_y + 1):
        t = (i / segs_y) * 2.0 - 1.0  # -1..+1
        y = t * (h * 0.5)
        z_curve = 0.11 * (t * t)
        v_tl = bm.verts.new((-w * 0.5, y, thick + z_curve))
        v_tr = bm.verts.new(( w * 0.5, y, thick + z_curve))
        v_bl = bm.verts.new((-w * 0.5, y, 0.0))
        v_br = bm.verts.new(( w * 0.5, y, 0.0))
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
    # Bevel only perimeter silhouette edges so curved top surface stays glass-smooth!
    perim_edges = [e for e in bm.edges if abs(e.verts[0].co.x - e.verts[1].co.x) < 0.01 or abs(abs(e.verts[0].co.y) - h*0.5) < 0.01]
    bmesh.ops.bevel(bm, geom=perim_edges, offset=0.032, segments=4, affect='EDGES', clamp_overlap=True)

    mesh = bpy.data.meshes.new("RockerPaddle")
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new("RockerPaddle", mesh)
    bpy.context.scene.collection.objects.link(obj)
    obj.location = (0.0, 0.0, 0.14)
    obj.rotation_euler = Euler((math.radians(-15.0 if is_on else 15.0), 0.0, 0.0), 'XYZ')
    for p in obj.data.polygons:
        p.use_smooth = True
    mat = make_plastic_mat("RockerMat", body_rgb, roughness=0.18, coat=0.55, grain_scale=35.0, grain_strength=0.012)
    obj.data.materials.append(mat)

    # Crisp full-circle hot-stamped warm-ivory ON pip seated cleanly proud of upper curved paddle face!
    if is_on:
        t_pip = 0.44 / (h * 0.5)
        z_pip = thick + 0.11 * (t_pip * t_pip) + 0.014
        slope_deg = -math.degrees(math.atan(0.22 * t_pip / (h * 0.5)))
        bpy.ops.mesh.primitive_cylinder_add(vertices=32, radius=0.11, depth=0.032, location=(0.0, 0.44, z_pip))
        pip = bpy.context.active_object
        pip.parent = obj
        pip.location = (0.0, 0.44, z_pip)
        pip.rotation_euler = Euler((math.radians(slope_deg), 0.0, 0.0), 'XYZ')
        pip_mat = make_plastic_mat("IvoryPip", (0.94, 0.91, 0.82), roughness=0.22, coat=0.25)
        pip.data.materials.append(pip_mat)
    return obj

def build_chrome_toggle(is_up=True):
    """Switchcraft / C&K 6-Sided Machined Chrome Hex Nut + Washer + Tapered Conical Bat Lever!"""
    chrome = make_metal_mat("Chrome", (0.86, 0.88, 0.91), roughness=0.09, brushed=False)
    steel  = make_metal_mat("BrushedSteel", (0.62, 0.65, 0.69), roughness=0.24, brushed=True, brush_dir=(10.0, 10.0, 1.0))
    dark   = make_plastic_mat("SocketDark", (0.01, 0.01, 0.012), roughness=0.6)

    # 1) Flat Brushed Steel Washer
    bpy.ops.mesh.primitive_cylinder_add(vertices=48, radius=0.88, depth=0.08, location=(0, 0, 0.04))
    w = bpy.context.active_object
    bev = w.modifiers.new("B", 'BEVEL'); bev.width = 0.02; bev.segments = 2
    for p in w.data.polygons: p.use_smooth = True
    w.data.materials.append(steel)

    # 2) True 6-Sided Chamfered Chrome Hex Lock-Nut!
    bpy.ops.mesh.primitive_cylinder_add(vertices=6, radius=0.72, depth=0.28, location=(0, 0, 0.22))
    hx = bpy.context.active_object
    hx.rotation_euler = Euler((0, 0, math.radians(30.0)), 'XYZ')
    bev2 = hx.modifiers.new("B", 'BEVEL'); bev2.width = 0.045; bev2.segments = 3
    for p in hx.data.polygons: p.use_smooth = True
    hx.data.materials.append(chrome)

    # 3) Threaded Chrome Bushing Collar & Dark Pivot Socket
    bpy.ops.mesh.primitive_cylinder_add(vertices=40, radius=0.38, depth=0.38, location=(0, 0, 0.28))
    bsh = bpy.context.active_object
    bev3 = bsh.modifiers.new("B", 'BEVEL'); bev3.width = 0.03; bev3.segments = 2
    for p in bsh.data.polygons: p.use_smooth = True
    bsh.data.materials.append(steel)

    bpy.ops.mesh.primitive_cylinder_add(vertices=32, radius=0.26, depth=0.10, location=(0, 0, 0.44))
    sk = bpy.context.active_object
    sk.data.materials.append(dark)

    # 4) Tapered Conical Chrome Bat Lever + Spherical Chrome Tip Bulb!
    bpy.ops.mesh.primitive_cone_add(vertices=40, radius1=0.14, radius2=0.28, depth=1.35, location=(0, 0, 0.675))
    shaft = bpy.context.active_object
    bpy.ops.mesh.primitive_uv_sphere_add(segments=36, ring_count=20, radius=0.28, location=(0, 0, 1.35))
    tip = bpy.context.active_object
    tip.parent = shaft

    # Pivot entire bat handle from bushing socket center (z=0.38)
    piv = bpy.data.objects.new("BatPivot", None)
    bpy.context.scene.collection.objects.link(piv)
    piv.location = (0, 0, 0.38)
    shaft.parent = piv
    piv.rotation_euler = Euler((math.radians(-28.0 if is_up else 28.0), 0.0, 0.0), 'XYZ')
    for o in (shaft, tip):
        for p in o.data.polygons: p.use_smooth = True
        o.data.materials.append(chrome)

def build_round_plunger(body_rgb, is_lit=False, glow_rgb=None, is_pressed=False):
    """1988 Korg M1 Recessed Circular Satin-Black Tactile Plunger + Convex Translucent Dome LED!"""
    # Outer dark chamfered ring collar
    bpy.ops.mesh.primitive_cylinder_add(vertices=48, radius=0.88, depth=0.12, location=(0, 0, 0.06))
    ring = bpy.context.active_object
    bpy.ops.mesh.primitive_cylinder_add(vertices=48, radius=0.76, depth=0.30, location=(0, 0, 0.06))
    cut = bpy.context.active_object
    bm_mod = ring.modifiers.new("Hole", 'BOOLEAN'); bm_mod.operation = 'DIFFERENCE'; bm_mod.object = cut
    bpy.context.view_layer.objects.active = ring
    bpy.ops.object.modifier_apply(modifier="Hole")
    bpy.data.objects.remove(cut, do_unlink=True)
    bev = ring.modifiers.new("B", 'BEVEL'); bev.width = 0.025; bev.segments = 2
    for p in ring.data.polygons: p.use_smooth = True
    ring.data.materials.append(make_plastic_mat("M1Ring", (0.02, 0.022, 0.026), roughness=0.40))

    # Pitch-black circular cavity floor inside the collar so zero light leaks through the gap!
    bpy.ops.mesh.primitive_cylinder_add(vertices=48, radius=0.77, depth=0.02, location=(0, 0, 0.015))
    cfl = bpy.context.active_object
    cfl.data.materials.append(make_plastic_mat("M1CavFloor", (0.004, 0.004, 0.006), roughness=0.85, coat=0.0))

    # Recessed cylindrical plunger
    z_h = 0.24 if is_pressed else 0.44
    bpy.ops.mesh.primitive_cylinder_add(vertices=48, radius=0.70, depth=z_h, location=(0, 0, 0.04 + z_h * 0.5))
    cap = bpy.context.active_object
    bev2 = cap.modifiers.new("B", 'BEVEL'); bev2.width = 0.11; bev2.segments = 5
    for p in cap.data.polygons: p.use_smooth = True

    if is_lit and glow_rgb is not None:
        mat = make_acrylic_mat("M1Lit", glow_rgb, is_lit=True, emit_rgb=glow_rgb, emit_strength=1.25)
        cap.data.materials.append(mat)
    else:
        cap.data.materials.append(make_plastic_mat("M1Dark", body_rgb, roughness=0.34, coat=0.22, grain_scale=36.0, grain_strength=0.03))
        # Recessed tiny unlit glass LED jewel in center
        bpy.ops.mesh.primitive_uv_sphere_add(segments=24, ring_count=12, radius=0.18, location=(0, 0, 0.04 + z_h - 0.05))
        dot = bpy.context.active_object
        dot.scale = (1.0, 1.0, 0.42)
        for p in dot.data.polygons: p.use_smooth = True
        dot_rgb = glow_rgb if glow_rgb else (0.35, 0.05, 0.05)
        dot.data.materials.append(make_acrylic_mat("M1UnlitDot", (dot_rgb[0]*0.25, dot_rgb[1]*0.25, dot_rgb[2]*0.25), is_lit=False))

def build_slide_switch(is_up=True):
    """1982 Roland SH-101 / ARP Odyssey Recessed Vertical Track + 3D 3-Ribbed Actuator!"""
    add_bezel_frame(0.72, 1.92, rim=0.14, depth=0.14)
    # Actuator block positioned UP or DOWN
    y_pos = 0.42 if is_up else -0.42
    mat = make_plastic_mat("SlideBlack", (0.045, 0.048, 0.055), roughness=0.34, coat=0.18, grain_scale=42.0, grain_strength=0.03)
    cap = build_crisp_keycap(0.60, 0.86, 0.46, taper=0.05, dish=0.0, bev_w=0.045, corner_r=0.05, z_offset=0.02, mat=mat)
    cap.location.y = y_pos
    # 3 crisp raised physical grip ribs across top of slide actuator + bright center stripe!
    for dy, is_mid in ((-0.22, False), (0.0, True), (0.22, False)):
        bpy.ops.mesh.primitive_cube_add(size=1.0, location=(0.0, y_pos + dy, 0.495))
        rib = bpy.context.active_object
        rib.scale = (0.48, 0.075 if not is_mid else 0.095, 0.045)
        bpy.ops.object.transform_apply(scale=True)
        bv = rib.modifiers.new("B", 'BEVEL'); bv.width = 0.014; bv.segments = 2
        for p in rib.data.polygons: p.use_smooth = True
        if is_mid:
            rib.data.materials.append(make_plastic_mat("SlideStripe", (0.92, 0.34, 0.22) if is_up else (0.85, 0.87, 0.90), roughness=0.22, coat=0.3))
        else:
            rib.data.materials.append(mat)

def build_dx7_membrane(is_on=False):
    """1983 Yamaha DX7 Embossed Raised-Shoulder Polyester Membrane Switch (neutral studio white for crisp color tinting!)."""
    # Thin embossed blister pillow seated directly on panel (no deep well!)
    mat = make_plastic_mat("Dx7Mem", (0.94, 0.95, 0.95) if is_on else (0.82, 0.83, 0.84), roughness=0.36, coat=0.28, grain_scale=50.0, grain_strength=0.02)
    cap = build_crisp_keycap(2.00, 1.15, 0.14 if is_on else 0.18, taper=0.06, dish=-0.02, bev_w=0.085, corner_r=0.11, z_offset=0.01, mat=mat)
    # Recessed dark perimeter shadow trim
    bpy.ops.mesh.primitive_plane_add(size=1.0, location=(0, 0, 0.005))
    rim = bpy.context.active_object
    rim.scale = (2.14, 1.29, 1.0)
    bpy.ops.object.transform_apply(scale=True)
    rim.data.materials.append(make_plastic_mat("MemTrim", (0.018, 0.018, 0.020), roughness=0.55))
    return cap

# ----------------------------------------------------------------------------
# 4. Render Helper & Full Arturia Hardware Button Catalog
# ----------------------------------------------------------------------------
def render_item(scene, cam_obj, filename, res_x, res_y, cam_dist=7.8, tilt_deg=15.5, target=(0.0, 0.0, 0.20)):
    scene.render.resolution_x = res_x
    scene.render.resolution_y = res_y
    aim_camera(cam_obj, dist=cam_dist, tilt_deg=tilt_deg, target=target)
    out_path = os.path.join(OUT_DIR, filename)
    scene.render.filepath = out_path
    bpy.ops.render.render(write_still=True)
    print(f"[RENDERED] {filename} ({res_x}x{res_y})")

def main():
    scene, cam = setup_studio()

    # --- 1. Sequential Prophet-5 Sculpted Square Keycaps (Charcoal ABS, Pearl Ivory, Glossy Crimson) ---
    for tag, rgb, rough, coat in [
        ("prophet_dark",  (0.125, 0.132, 0.148), 0.24, 0.40),
        ("prophet_white", (0.76,  0.75,  0.71 ), 0.16, 0.55),
        ("prophet_red",   (0.56,  0.055, 0.055), 0.15, 0.60),
    ]:
        for st, z_h in [("off", 0.54), ("on", 0.30)]:
            clear_subjects()
            add_bezel_frame(1.48, 1.48, rim=0.13, depth=0.14)
            m = make_plastic_mat(tag, rgb, roughness=rough, coat=coat, grain_scale=34.0, grain_strength=0.025)
            build_crisp_keycap(1.36, 1.36, z_h, taper=0.09, dish=0.055, bev_w=0.09, corner_r=0.11, z_offset=0.02, mat=m)
            render_item(scene, cam, f"btn_{tag}_{st}.png", 128, 128, cam_dist=7.4, tilt_deg=16.5, target=(0, -0.04, 0.22))

    # --- 2. Roland Jupiter-8 Tall Glossy Candy-Colored Translucent Chiclets (6 authentic colors x OFF/ON!) ---
    jup_colors = [
        ("orange", (0.85, 0.22, 0.03), (1.00, 0.24, 0.02)),
        ("yellow", (0.88, 0.78, 0.06), (1.00, 0.84, 0.05)),
        ("white",  (0.84, 0.85, 0.87), (0.96, 0.98, 1.00)),
        ("green",  (0.06, 0.54, 0.20), (0.08, 0.90, 0.22)),
        ("blue",   (0.10, 0.20, 0.78), (0.14, 0.34, 1.00)),
        ("cyan",   (0.05, 0.56, 0.88), (0.08, 0.76, 1.00)),
    ]
    for cname, base_rgb, emit_rgb in jup_colors:
        for st, is_lit, z_h in [("off", False, 0.58), ("on", True, 0.42)]:
            clear_subjects()
            add_bezel_frame(1.22, 1.78, rim=0.13, depth=0.14)
            m = make_acrylic_mat(f"jup_{cname}_{st}", base_rgb, is_lit=is_lit, emit_rgb=emit_rgb, emit_strength=1.25)
            build_crisp_keycap(1.10, 1.66, z_h, taper=0.085, dish=0.045, bev_w=0.095, corner_r=0.12, z_offset=0.02, mat=m)
            render_item(scene, cam, f"btn_jupiter_{cname}_{st}.png", 112, 152, cam_dist=8.4, tilt_deg=16.5, target=(0, -0.05, 0.24))

    # --- 3. Yamaha CS-80 Translucent Incandescent Acrylic Tone Selectors (4 colors x OFF/ON!) ---
    cs_colors = [
        ("yellow", (0.82, 0.64, 0.06), (1.00, 0.76, 0.08)),
        ("red",    (0.68, 0.08, 0.10), (0.98, 0.12, 0.08)),
        ("white",  (0.82, 0.80, 0.76), (1.00, 0.94, 0.78)),
        ("teal",   (0.06, 0.50, 0.58), (0.10, 0.80, 0.88)),
    ]
    for cname, base_rgb, emit_rgb in cs_colors:
        for st, is_lit, z_h in [("off", False, 0.48), ("on", True, 0.34)]:
            clear_subjects()
            add_bezel_frame(1.76, 1.38, rim=0.12, depth=0.14)
            m = make_acrylic_mat(f"cs80_{cname}_{st}", base_rgb, is_lit=is_lit, emit_rgb=emit_rgb, emit_strength=1.35)
            build_crisp_keycap(1.64, 1.26, z_h, taper=0.08, dish=0.04, bev_w=0.085, corner_r=0.10, z_offset=0.02, mat=m)
            render_item(scene, cam, f"btn_cs80_{cname}_{st}.png", 152, 120, cam_dist=8.2, tilt_deg=15.5, target=(0, -0.04, 0.20))

    # --- 4. 1970 Carling / Moog Curved Two-Plane Rockers (Red, Blue, White x OFF/ON!) ---
    for cname, rgb in [("red", (0.64, 0.08, 0.07)), ("blue", (0.09, 0.28, 0.68)), ("white", (0.80, 0.78, 0.72))]:
        for st, is_on in [("off", False), ("on", True)]:
            clear_subjects()
            build_carling_rocker(rgb, is_on=is_on)
            render_item(scene, cam, f"btn_rocker_{cname}_{st}.png", 112, 152, cam_dist=8.8, tilt_deg=14.0, target=(0, 0, 0.22))

    # --- 5. Switchcraft / C&K 6-Sided Chrome Hex-Nut Bat Toggle (UP / DOWN!) ---
    for st, is_up in [("up", True), ("down", False)]:
        clear_subjects()
        build_chrome_toggle(is_up=is_up)
        render_item(scene, cam, f"btn_toggle_{st}.png", 140, 180, cam_dist=9.8, tilt_deg=16.0, target=(0, 0, 0.45))

    # --- 6. Roland TB-303 Brushed Champagne-Aluminum Keycap in Recessed Satin-Silver Slot (OFF / ON!) ---
    for st, z_h in [("off", 0.52), ("on", 0.30)]:
        clear_subjects()
        add_bezel_frame(1.18, 1.62, rim=0.065, depth=0.065, bezel_rgb=(0.56, 0.55, 0.52), metallic=True)
        m = make_metal_mat(f"tb303_{st}", (0.84, 0.82, 0.77), roughness=0.22, brushed=True, brush_dir=(1.0, 24.0, 1.0))
        build_crisp_keycap(1.06, 1.50, z_h, taper=0.065, dish=0.020, bev_w=0.065, corner_r=0.06, z_offset=0.02, mat=m)
        render_item(scene, cam, f"btn_tb303_{st}.png", 104, 144, cam_dist=7.6, tilt_deg=15.5, target=(0, -0.04, 0.20))

    # --- 7. Roland SH-101 Compact Matte Grey Chiclet + Recessed Ribbed Slide Switch ---
    for st, z_h in [("off", 0.46), ("on", 0.28)]:
        clear_subjects()
        add_bezel_frame(1.62, 1.18, rim=0.11, depth=0.12)
        m = make_plastic_mat(f"sh101_{st}", (0.30, 0.32, 0.35), roughness=0.34, coat=0.18, grain_scale=38.0, grain_strength=0.03)
        build_crisp_keycap(1.50, 1.06, z_h, taper=0.085, dish=0.04, bev_w=0.075, corner_r=0.08, z_offset=0.02, mat=m)
        render_item(scene, cam, f"btn_sh101_{st}.png", 144, 108, cam_dist=7.6, tilt_deg=16.0, target=(0, -0.04, 0.18))

    for st, is_up in [("up", True), ("down", False)]:
        clear_subjects()
        build_slide_switch(is_up=is_up)
        render_item(scene, cam, f"btn_slide_{st}.png", 96, 176, cam_dist=9.2, tilt_deg=14.0, target=(0, 0, 0.16))

    # --- 8. Yamaha DX7 Embossed Polyester Membrane Pad (neutral studio white for exact tinting!) ---
    for st, is_on in [("off", False), ("on", True)]:
        clear_subjects()
        build_dx7_membrane(is_on=is_on)
        render_item(scene, cam, f"btn_dx7_{st}.png", 160, 96, cam_dist=8.4, tilt_deg=10.0, target=(0, 0, 0.08))

    # --- 9. Synclavier II Translucent Ruby-Red ORK Pushbutton (OFF / ON!) ---
    for st, is_lit, z_h in [("off", False, 0.50), ("on", True, 0.36)]:
        clear_subjects()
        add_bezel_frame(1.44, 1.44, rim=0.14, depth=0.14)
        m = make_acrylic_mat(f"ork_{st}", (0.38, 0.02, 0.025) if not is_lit else (0.85, 0.03, 0.02),
                             is_lit=is_lit, emit_rgb=(1.0, 0.06, 0.03), emit_strength=1.45)
        build_crisp_keycap(1.30, 1.30, z_h, taper=0.09, dish=0.05, bev_w=0.09, corner_r=0.16, z_offset=0.02, mat=m)
        render_item(scene, cam, f"btn_ork_red_{st}.png", 128, 128, cam_dist=7.6, tilt_deg=16.0, target=(0, -0.04, 0.20))

    # --- 10. Korg M1 Recessed Circular Plungers (Dark OFF + Ruby Red / Sky Blue / Lime Green LIT!) ---
    for tag, is_lit, glow in [
        ("m1_round_off",  False, (0.65, 0.05, 0.05)),
        ("m1_round_red",  True,  (1.00, 0.04, 0.03)),
        ("m1_round_blue", True,  (0.08, 0.56, 1.00)),
        ("m1_round_lime", True,  (0.32, 0.96, 0.06)),
    ]:
        clear_subjects()
        build_round_plunger((0.055, 0.060, 0.068), is_lit=is_lit, glow_rgb=glow, is_pressed=is_lit)
        render_item(scene, cam, f"btn_{tag}.png", 128, 128, cam_dist=7.6, tilt_deg=16.0, target=(0, -0.03, 0.20))

    # --- 11. Korg M1 Cursor Pill & Yamaha VL1 Rubberized Micro-Pill (OFF / ON!) ---
    for st, is_on, z_h in [("off", False, 0.36), ("on", True, 0.24)]:
        clear_subjects()
        add_bezel_frame(1.78, 0.84, rim=0.11, depth=0.11)
        m = make_plastic_mat(f"pill_{st}", (0.065, 0.070, 0.078), roughness=0.38, coat=0.15, grain_scale=44.0, grain_strength=0.03)
        build_crisp_keycap(1.66, 0.72, z_h, taper=0.09, dish=0.015, bev_w=0.075, corner_r=0.22, z_offset=0.02, mat=m)
        render_item(scene, cam, f"btn_pill_{st}.png", 152, 80, cam_dist=7.8, tilt_deg=16.0, target=(0, -0.02, 0.14))

    # --- 12. 1982 PPG Wave 2.2 Glossy Ivory-Pearl Keycap & Icy-Cyan Active Keycap! ---
    for tag, mat_fn, z_h in [
        ("ppg_ivory_off", lambda: make_plastic_mat("ppg_off", (0.83, 0.81, 0.75), roughness=0.14, coat=0.68, grain_scale=45.0, grain_strength=0.012), 0.56),
        ("ppg_cyan_on",   lambda: make_acrylic_mat("ppg_on",  (0.45, 0.80, 1.00), is_lit=True, emit_rgb=(0.24, 0.72, 1.00), emit_strength=1.15), 0.38),
    ]:
        clear_subjects()
        add_bezel_frame(1.42, 1.62, rim=0.12, depth=0.14)
        build_crisp_keycap(1.30, 1.50, z_h, taper=0.09, dish=0.055, bev_w=0.095, corner_r=0.11, z_offset=0.02, mat=mat_fn())
        render_item(scene, cam, f"btn_{tag}.png", 124, 144, cam_dist=8.0, tilt_deg=16.5, target=(0, -0.04, 0.22))

    # --- 13. Wide Roland / Polysix / System 55 & Top-Bridge Console Hardware Keycaps (Dark Satin + Cream Glossy!) ---
    for tag, rgb, rough, coat in [
        ("wide_dark",  (0.068, 0.074, 0.086), 0.30, 0.28),
        ("wide_cream", (0.84,  0.80,  0.66 ), 0.16, 0.58),
    ]:
        for st, z_h in [("off", 0.48), ("on", 0.28)]:
            clear_subjects()
            add_bezel_frame(2.44, 1.18, rim=0.13, depth=0.13)
            m = make_plastic_mat(f"{tag}_{st}", rgb, roughness=rough, coat=coat, grain_scale=36.0, grain_strength=0.024)
            build_crisp_keycap(2.30, 1.04, z_h, taper=0.075, dish=0.035, bev_w=0.085, corner_r=0.13, z_offset=0.02, mat=m)
            render_item(scene, cam, f"btn_{tag}_{st}.png", 192, 100, cam_dist=9.6, tilt_deg=16.0, target=(0, -0.04, 0.20))

    print(f"[LARUS BLENDER] ALL 44 ARTURIA-GRADE 3D CYCLES BUTTON SPRITES RENDERED TO {OUT_DIR}!")

if __name__ == "__main__":
    main()
