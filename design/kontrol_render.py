# SPDX-License-Identifier: GPL-3.0-or-later
# Theremin 53 - wide picture for the display of the Kontrol S49 MK3, derived from design/render.py
# blender -b --factory-startup -P design/kontrol_render.py -- design <out.png> [scale] [samples]
import bpy, sys, os, math, random
from mathutils import Vector
A = sys.argv[sys.argv.index("--") + 1:]
HERE = os.path.abspath(A[0]); sys.path.insert(0, HERE); sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import layout as L, kontrol_layout as M
for k_, v_ in vars(M).items():
    if k_.isupper(): setattr(L, k_, v_)
out, what = os.path.abspath(A[1]), "case"
scale = float(A[2]) if len(A) > 2 else 1280 / L.W
samples = int(A[3]) if len(A) > 3 else 96
U = 0.01
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
P = lambda x, y, z=0: Vector((x * U, -y * U, z * U))

# ---------- materials
def mat(name, col=(.5, .5, .5), rough=.4, metal=0, **k):
    m = bpy.data.materials.new(name); m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*col, 1); b.inputs["Roughness"].default_value = rough; b.inputs["Metallic"].default_value = metal
    for n, v in k.items():
        n = n.replace("_", " ")
        if n in b.inputs: b.inputs[n].default_value = v
    return m
def bump(m, kind, sc_, strength, dist=.01, detail=2):
    nt = m.node_tree; b = nt.nodes["Principled BSDF"]
    tc = nt.nodes.new("ShaderNodeTexCoord"); t = nt.nodes.new("ShaderNodeTex" + kind); t.inputs["Scale"].default_value = sc_
    if "Detail" in t.inputs: t.inputs["Detail"].default_value = detail
    bp = nt.nodes.new("ShaderNodeBump"); bp.inputs["Strength"].default_value = strength; bp.inputs["Distance"].default_value = dist
    nt.links.new(tc.outputs["Object"], t.inputs["Vector"]); nt.links.new(t.outputs[0], bp.inputs["Height"]); nt.links.new(bp.outputs[0], b.inputs["Normal"])
    return t
def srgb(h):
    c = [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return tuple(x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in c)

hammer = mat("hammer", srgb("56665F"), .34, .35, Coat_Weight=.5, Coat_Roughness=.12)
bump(hammer, "Noise", 11, .5, .02, 1)
wear = hammer.node_tree  # slight tone variation so the paint is not a flat fill
ns = wear.nodes.new("ShaderNodeTexNoise"); ns.inputs["Scale"].default_value = 1.1; ns.inputs["Detail"].default_value = 3
cr = wear.nodes.new("ShaderNodeValToRGB"); cr.color_ramp.elements[0].position = .3; cr.color_ramp.elements[1].position = .75
cr.color_ramp.elements[0].color = (*srgb("5B6C65"), 1); cr.color_ramp.elements[1].color = (*srgb("74867D"), 1)
wear.links.new(ns.outputs[0], cr.inputs[0]); wear.links.new(cr.outputs[0], wear.nodes["Principled BSDF"].inputs["Base Color"])
nickel = mat("nickel", (.72, .70, .66), .2, 1); bump(nickel, "Noise", 9, .03, .01, 3)
dark = mat("dark", srgb("26221F"), .32, 0, Coat_Weight=.6, Coat_Roughness=.1)
bake = mat("bakelite", srgb("1D1512"), .22, 0, Coat_Weight=.8, Coat_Roughness=.08)
cream = mat("cream", srgb("E3D7B8"), .55); bump(cream, "Noise", 40, .05, .005, 4)
chart = mat("chart", srgb("DDD0AE"), .62); bump(chart, "Noise", 60, .04, .004, 4)
porc = mat("porcelain", srgb("E9E4D6"), .12, 0, Coat_Weight=1., Coat_Roughness=.03)
wall = mat("wall", srgb("3A4445"), .9); bump(wall, "Noise", 3.2, .5, .06, 5)
crt = mat("crt", srgb("0B1510"), .06, 0, Coat_Weight=1., Coat_Roughness=.02)
steel = mat("plates", (.22, .22, .22), .38, .9)
black = mat("black", (.012, .012, .012), .45)
glass = bpy.data.materials.new("glass"); glass.use_nodes = True; nt = glass.node_tree; nt.nodes.clear()
o_ = nt.nodes.new("ShaderNodeOutputMaterial"); mx = nt.nodes.new("ShaderNodeMixShader"); tr = nt.nodes.new("ShaderNodeBsdfTransparent"); gl = nt.nodes.new("ShaderNodeBsdfGlossy")
gl.inputs["Roughness"].default_value = .03; tr.inputs[0].default_value = (.93, .95, .94, 1)
fr = nt.nodes.new("ShaderNodeFresnel"); fr.inputs[0].default_value = 1.5
nt.links.new(fr.outputs[0], mx.inputs[0]); nt.links.new(tr.outputs[0], mx.inputs[1]); nt.links.new(gl.outputs[0], mx.inputs[2]); nt.links.new(mx.outputs[0], o_.inputs[0])
def emit(name, col, s):
    m = bpy.data.materials.new(name); m.use_nodes = True; n = m.node_tree; n.nodes.clear()
    e = n.nodes.new("ShaderNodeEmission"); e.inputs[0].default_value = (*col, 1); e.inputs[1].default_value = s
    n.links.new(e.outputs[0], n.nodes.new("ShaderNodeOutputMaterial").inputs[0]); return m

# ---------- shapes
def add(name, verts, faces, m, bev=0, seg=4, smooth=True):
    me = bpy.data.meshes.new(name); me.from_pydata(verts, [], faces); me.update()
    ob = bpy.data.objects.new(name, me); sc.collection.objects.link(ob); me.materials.append(m)
    if smooth:
        for p in me.polygons: p.use_smooth = len(p.vertices) == 4
    if bev:
        b = ob.modifiers.new("b", "BEVEL"); b.width = bev * U; b.segments = seg; b.limit_method = 'ANGLE'; b.angle_limit = math.radians(40); b.harden_normals = False
    return ob
def rr(x, y, w, h, r, n=10):
    pts = []
    for cx, cy, a0 in ((x + w - r, y + r, -90), (x + w - r, y + h - r, 0), (x + r, y + h - r, 90), (x + r, y + r, 180)):
        for i in range(n + 1):
            a = math.radians(a0 + 90 * i / n); pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return pts
def prism(name, pts, z0, z1, m, bev=0, seg=4):
    n = len(pts); v = [P(px, py, z0) for px, py in pts] + [P(px, py, z1) for px, py in pts]
    f = [tuple(range(n)), tuple(range(2 * n - 1, n - 1, -1))] + [(i, i + n, (i + 1) % n + n, (i + 1) % n) for i in range(n)]
    return add(name, v, f, m, bev, seg)
def frame(name, a, b, z0, z1, m, bev=0):  # ring between two outlines with equal point count
    n = len(a); v = [P(*p, z0) for p in a] + [P(*p, z1) for p in a] + [P(*p, z0) for p in b] + [P(*p, z1) for p in b]; f = []
    for i in range(n):
        j = (i + 1) % n
        f += [(i, i + n, j + n, j), (i + n, i + 3 * n, j + 3 * n, j + n), (i + 3 * n, i + 2 * n, j + 2 * n, j + 3 * n)]
    return add(name, v, f, m, bev)
def lathe(name, cx, cy, prof, m, axis="z", n=64, flute=None):  # prof: (radius, height)
    v, f = [], []
    for k, (r, h) in enumerate(prof):
        for i in range(n):
            a = 2 * math.pi * i / n; rr_ = r + (flute(a, k) if flute else 0)
            if axis == "z": v.append(P(cx + rr_ * math.cos(a), cy + rr_ * math.sin(a), h))
            else: v.append(P(cx + rr_ * math.cos(a), cy - h, 0) + Vector((0, 0, rr_ * math.sin(a) * U)))
    for k in range(len(prof) - 1):
        for i in range(n):
            j = (i + 1) % n; f.append((k * n + i, k * n + j, (k + 1) * n + j, (k + 1) * n + i))
    f.append(tuple(range((len(prof) - 1) * n, len(prof) * n)))
    ob = add(name, v, f, m)
    for p in ob.data.polygons: p.use_smooth = True
    bpy.context.view_layer.objects.active = ob
    md = ob.modifiers.new("w", "EDGE_SPLIT"); md.split_angle = math.radians(38)
    return ob
def tube_curve(name, pts, r, m, cyclic=False):
    c = bpy.data.curves.new(name, 'CURVE'); c.dimensions = '3D'; c.bevel_depth = r * U; c.bevel_resolution = 6; c.resolution_u = 24
    s = c.splines.new('NURBS'); s.points.add(len(pts) - 1)
    for q, p in zip(s.points, pts): q.co = (*P(*p), 1)
    s.use_endpoint_u = True; s.order_u = 4; s.use_cyclic_u = cyclic
    ob = bpy.data.objects.new(name, c); sc.collection.objects.link(ob); c.materials.append(m); return ob
def screw(x, y, z, r=6):
    lathe("screw", x, y, [(r + 1.5, z), (r + 1.5, z + .8), (r, z + 1.2), (r * .9, z + 3), (r * .55, z + 4), (0.01, z + 4.2)], nickel, n=32)
    a = random.uniform(0, math.pi); dx, dy = math.cos(a) * r * .85, math.sin(a) * r * .85; w = .9
    nx, ny = -math.sin(a) * w, math.cos(a) * w
    prism("slot", [(x + dx + nx, y + dy + ny), (x - dx + nx, y - dy + ny), (x - dx - nx, y - dy - ny), (x + dx - nx, y + dy - ny)], z + 3, z + 4.6, black)
def area(x, y, z, sx, sy, power, col=(1, 1, 1), at=(550, 400, 0)):
    l = bpy.data.lights.new("a", 'AREA'); l.shape = 'RECTANGLE'; l.size = sx * U; l.size_y = sy * U; l.energy = power; l.color = col
    ob = bpy.data.objects.new("a", l); sc.collection.objects.link(ob); ob.location = P(x, y, z)
    ob.rotation_euler = (P(*at) - ob.location).to_track_quat('-Z', 'Y').to_euler(); return ob

# ---------- light and camera
w = bpy.data.worlds.new("w"); sc.world = w; w.use_nodes = True
nt = w.node_tree; bg = nt.nodes["Background"]; tc = nt.nodes.new("ShaderNodeTexCoord"); gr = nt.nodes.new("ShaderNodeSeparateXYZ"); rp = nt.nodes.new("ShaderNodeValToRGB")
nt.links.new(tc.outputs["Generated"], gr.inputs[0]); nt.links.new(gr.outputs["Y"], rp.inputs[0]); nt.links.new(rp.outputs[0], bg.inputs[0])
e = rp.color_ramp.elements; e[0].position = .30; e[0].color = (.025, .026, .03, 1); e[1].position = .80; e[1].color = (.50, .49, .46, 1)
bg.inputs[1].default_value = 1.1
for lx in (250, 1050): area(lx, -330, 640, 760, 260, 1050, (1, .95, .87), (lx + 300, 230, 0))
area(1990, 40, 520, 160, 700, 260, (.80, .90, 1.), (1300, 230, 0))
cam = bpy.data.cameras.new("c"); cam.type = 'ORTHO'; co = bpy.data.objects.new("c", cam); sc.collection.objects.link(co); sc.camera = co
def view(x, y, ww, hh, s):
    co.location = P(x + ww / 2, y + hh / 2, 900); cam.ortho_scale = max(ww, hh) * U; cam.clip_end = 50
    sc.render.resolution_x = round(ww * s); sc.render.resolution_y = round(hh * s); sc.render.resolution_percentage = 100
sc.render.engine = 'CYCLES'; sc.cycles.samples = samples; sc.cycles.use_denoising = True; sc.cycles.max_bounces = 6; sc.cycles.transparent_max_bounces = 16
sc.cycles.use_adaptive_sampling = True; sc.cycles.adaptive_threshold = .02
sc.view_settings.view_transform = 'AgX'; sc.view_settings.look = 'AgX - Medium High Contrast'; sc.view_settings.exposure = .35
sc.render.image_settings.file_format = 'PNG'; sc.render.image_settings.color_mode = 'RGBA'
def shoot(path): sc.render.filepath = os.path.abspath(path); bpy.ops.render.render(write_still=True)

# ---------- the instrument
hot = what == "hot"
random.seed(53)
prism("wall", [(-900, -900), (2800, -900), (2800, 1500), (-900, 1500)], -130, -128, wall)
wood = mat("wood", srgb("4A3322"), .45, 0, Coat_Weight=.3); wt = bump(wood, "Noise", 4, .12, .01, 6)
0 and prism("shelf", [(-600, 709), (1700, 709), (1700, 800), (-600, 800)], -128, 60, wood, 3)
x, y, cw, ch = L.CASE
prism("case", rr(x, y, cw, ch, 36, 16), -110, 0, hammer, 13, 6)
frame("trim", rr(x + 13, y + 13, cw - 26, ch - 26, 26, 14), rr(x + 17, y + 17, cw - 34, ch - 34, 22, 14), -1, 3.2, nickel, 1)
for sx in (x + 30, x + cw - 30):
    for sy in (y + 30, ): screw(sx, sy, 0)
for sx in (L.PLATE[0] + 11, L.PLATE[0] + L.PLATE[2] - 11):
    for sy in (L.PLATE[1] + 11, L.PLATE[1] + L.PLATE[3] - 11): screw(sx, sy, 2.6, 4)
# scope
cx, cy, r = L.SCOPE
lathe("bezel", cx, cy, [(r + 17, -1), (r + 17, 4), (r + 15, 8), (r + 9, 12), (r + 4, 12.5), (r + 1, 9), (r, 2), (r, -2)], nickel, n=160)
bpy.data.objects["bezel"].data.polygons  # open ring: remove the cap face
me = bpy.data.objects["bezel"].data; import bmesh; bm = bmesh.new(); bm.from_mesh(me); bm.faces.ensure_lookup_table(); bmesh.ops.delete(bm, geom=[bm.faces[len(bm.faces) - 1]], context='FACES'); bm.to_mesh(me); bm.free()
lathe("glass", cx, cy, [(r + 1.5, .4), (r * .9, 3.2), (r * .7, 6), (r * .45, 8), (r * .2, 9), (.01, 9.2)], crt, n=128)
for i in range(4):
    a = math.radians(45 + 90 * i); screw(cx + (r + 27) * math.cos(a), cy + (r + 27) * math.sin(a), 0, 4)
# chart plate
fx, fy, fw, fh = L.FIELD
prism("chart", rr(fx - 3, fy - 3, fw + 6, fh + 6, 5), -6, .8, chart)
frame("fieldframe", rr(fx - 13, fy - 13, fw + 26, fh + 26, 12, 8), rr(fx - 1, fy - 1, fw + 2, fh + 2, 5, 8), -4, 7, bake, 2.4)
frame("fieldlip", rr(fx - 1.4, fy - 1.4, fw + 2.8, fh + 2.8, 5, 8), rr(fx, fy, fw, fh, 4, 8), -4, 3.4, nickel, .5)
# preset window
px, py, pw, ph = L.PRESET
frame("pframe", rr(px - 4, py - 4, pw + 8, ph + 8, 6, 6), rr(px, py, pw, ph, 3, 6), -3, 4, nickel, 1); prism("pglass", rr(px - 1, py - 1, pw + 2, ph + 2, 3), -4, .7, cream)
phen = mat("phenolic", srgb("2B2825"), .42, 0, Coat_Weight=.25, Coat_Roughness=.3); bump(phen, "Noise", 55, .05, .004, 2)
qx, qy, qw, qh = L.PLATE; prism("plate", rr(qx, qy, qw, qh, 10), -1, 2.6, phen, .8)
# badge
f = bpy.data.curves.new("badge", 'FONT'); f.font = bpy.data.fonts.load(os.path.join(HERE, "fonts", "Molle-Regular.ttf")); f.body = "Theremin 53"
f.size = .52 * L.BADGE[2]; f.extrude = .022; f.bevel_depth = .011; f.bevel_resolution = 3; f.space_character = 1.02
b = bpy.data.objects.new("badge", f); sc.collection.objects.link(b); b.location = P(L.BADGE[0], L.BADGE[1], 3.2); f.materials.append(mat("badge", (.95, .92, .85), .34, 1))
bpy.context.view_layer.update(); print("badge width px", b.dimensions.x / U)
# tubes
fil = emit("fil", (1, .30, .06), 70 if hot else 9)
for i, tx in enumerate(L.TUBES):
    top = [96, 104, 104, 96][i]; tr_ = [21, 24, 24, 21][i]
    lathe("socket", tx, y + 2, [(tr_ + 6, 0), (tr_ + 6, 5), (tr_ + 4, 7), (tr_ - 1, 8)], bake, "y"); lathe("tbase", tx, y + 2, [(tr_ - 1, 6), (tr_ - 1, 22), (tr_ - 2.5, 24)], bake, "y")
    lathe("env", tx, y + 2, [(tr_ - 3, 23), (tr_ - 1, 30), (tr_, 38), (tr_, top - 24), (tr_ - 2, top - 15), (tr_ - 8, top - 7), (tr_ - 15, top - 3), (3, top - 1), (2, top + 4), (.01, top + 6)], glass, "y", 96)
    pl = tr_ * .52
    for s in (-1, 1): prism("plate", rr(tx + s * pl * .62 - pl * .5, y - top + 26, pl, top - 60, 2), -pl, pl * .8, steel, 1)
    for yy in (y - top + 22, y - 32): lathe("mica", tx, yy, [(tr_ * .86, 0), (tr_ * .86, 1.4), (.01, 1.5)], cream, "y", 40)
    prism("heater", [(tx - 1.6, y - top + 23), (tx + 1.6, y - top + 23), (tx + 1.6, y - 31), (tx - 1.6, y - 31)], 0, 3, fil)
    for s in (-1, 1): prism("heat2", [(tx + s * 5 - 2.2, y - top + 13), (tx + s * 5 + 2.2, y - top + 13), (tx + s * 5 + 2.2, y - top + 18), (tx + s * 5 - 2.2, y - top + 18)], 0, 3, fil)
    getter = lathe("getter", tx, y + 2, [(tr_ - 2.6, top - 16), (tr_ - 8.6, top - 8), (tr_ - 15.4, top - 4), (2, top - 2)], nickel, "y", 64)
    l = bpy.data.lights.new("p", 'POINT'); l.energy = 5.5 if hot else .5; l.color = (1, .42, .14); l.shadow_soft_size = .05
    lo = bpy.data.objects.new("p", l); sc.collection.objects.link(lo); lo.location = P(tx, y - top * .5, 26)
# transformer
prism("trafo", rr(L.TRAFO + -65, y - 68, 130, 72, 8), -70, 10, dark, 5); prism("lam", rr(L.TRAFO + -75, y - 52, 150, 44, 2), -50, -10, steel, 1)
for sx in (L.TRAFO - 55, L.TRAFO + 55): screw(sx, y - 56, 10, 4)
prism("plate2", rr(L.TRAFO + -35, y - 46, 70, 26, 3), 9, 11, nickel, .6)
# pitch rod (right) and volume loop (left)
lathe("ins", L.ROD, y + 2, [(20, 0), (20, 5), (15, 8), (18, 13), (18, 16), (12, 20), (15, 25), (15, 28), (9, 32), (11, 36), (11, 39), (6, 42)], porc, "y")
lathe("ferr", L.ROD, y + 2, [(6.5, 41), (6.5, 52), (5, 54)], nickel, "y"); lathe("rod", L.ROD, y + 2, [(4, 50), (4, 400)], nickel, "y")
for ly in L.LOOP: lathe("lins", 0, 0, [(13, 0), (13, 3), (10, 5), (12, 9), (12, 11), (6, 14)], porc, "y"); o = bpy.context.view_layer.objects.active; o.rotation_euler = (0, 0, math.radians(90)); o.location = P(x + 2, ly, -40)
l0, l1 = L.LOOP; lm = (l0 + l1) / 2
tube_curve("loop", [(x - 8, l0, -40), (x - 26, l0, -40), (x - 62, l0 - 3, -40), (x - 67, lm - 20, -40), (x - 67, lm + 20, -40), (x - 62, l1 + 3, -40), (x - 26, l1, -40), (x - 8, l1, -40)], 5, nickel)

view(0, 0, L.W, L.H, scale)
shoot(out)
