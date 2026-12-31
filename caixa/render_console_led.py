"""Confere encaixes com peças simuladas e renderiza. Uso: blender -b --python render_console_led.py -- PASTA"""
import bpy, math, os, sys
from mathutils import Vector
S = sys.argv[sys.argv.index('--') + 1]; C = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'console_led.py')
bpy.ops.wm.read_factory_settings(use_empty=True); sc = bpy.context.scene
g = {'__file__': C, '__name__': 'console'}; exec(open(C, encoding='utf-8').read(), g)
P, caixa, cil, boo, diag = (g[k] for k in ('P', 'caixa', 'cil', 'booleano', 'diagnostico'))
ZC, ZB, ZF, GB, M = (g[k] for k in ('ZC', 'ZB', 'ZF', 'GB', 'M'))
pecas = dict(moldura=g['moldura'](), grade=g['grade'](), corpo=g['corpo'](), fundo=g['fundo']())
mock = {}
a = P['difusor'][0] / 2; mock['difusor'] = caixa(-a, a, -a, a, GB, GB + P['difusor'][1])
def matriz(tx, ty):
    o = caixa(tx + .05, tx + 79.95, ty + .05, ty + 79.95, 0.05, 0.6)
    ex = [caixa(tx + 5 + 10 * i - 2.5, tx + 5 + 10 * i + 2.5, ty + 5 + 10 * j - 2.5, ty + 5 + 10 * j + 2.5, 0.5, 2.2) for i in range(8) for j in range(8)]
    ex += [caixa(tx + 10 * i - 1, tx + 10 * i + 1, ty + 5 + 10 * j - 1.5, ty + 5 + 10 * j + 1.5, 0.5, 1.6) for i in range(1, 8) for j in range(8)]
    ex += [caixa(tx + 14, tx + 67, ty + 17, ty + 24, -2.5, 0.2)]
    return boo(o, ex, 'UNION')
for n, (x, y) in enumerate([(-80, 0), (0, 0), (-80, -80), (0, -80)]): mock[f'matriz{n+1}'] = matriz(x, y)
x0, x1 = g['esp_x'](); lx, ly, le = P['esp']; h = P['esp_h']; y = P['esp_y']
e = caixa(x0, x1, y - ly / 2, y + ly / 2, ZC - h - le, ZC - h)
mock['esp32'] = boo(e, [caixa(x1 - 7, x1 + 1.2, y + s * 5.8 - 4.5, y + s * 5.8 + 4.5, ZC - h - .1, ZC - h + 3.2) for s in (-1, 1)] +
    [caixa(x0 + 4, x1 - 4, y + s * 11.4 - 1.2, y + s * 11.4 + 1.2, ZC - h - le - 16.5, ZC - h - le + .1) for s in (-1, 1)] +
    [caixa(x0 - 6.4, x0 + 19, y - 9, y + 9, ZC - h - .1, ZC - h + 3.2)], 'UNION')
(lx, ly, le), (cx, cy), h = P['perf'], P['perf_xy'], P['perf_h']
mock['placa'] = boo(caixa(cx - lx / 2, cx + lx / 2, cy - ly / 2, cy + ly / 2, ZC - h - le, ZC - h),
    [caixa(cx - 12, cx + 13, cy - 8, cy + 8, ZC - h - le - 12, ZC - h - le + .1), caixa(cx - 10, cx + 10, cy + 9, cy + 19, ZC - h - le - 10, ZC - h - le + .1)], 'UNION')
zu = ZC - P['vao'] / 2; x = P['usbc_x']
mock['usbc'] = boo(caixa(x - 6.1, x + 6.1, M - 9.5, M, zu - 2.6, zu + 2.6), [caixa(x - 7.9, x + 7.9, M + .02, M + 2, zu - 4.75, zu + 4.75)], 'UNION')
for i, (px, py) in enumerate(g['cantos_furo']()):
    mock[f'parafuso{i}'] = boo(cil(px, py, 2.5, ZC - .1, ZC + 12), [cil(px, py, 5.6, ZC - 2.4, ZC - .02)], 'UNION')
bx, by = P['buzzer']; mock['buzzer'] = boo(cil(bx, by, 12, ZB + .05, ZB + 9.5), [caixa(bx - 6.5, bx + 26, by - 6.5, by + 6.5, ZB + 9.4, ZB + 11)], 'UNION')
def inter(p, q):
    t = p.copy(); t.data = p.data.copy(); sc.collection.objects.link(t); r = q.copy(); r.data = q.data.copy(); sc.collection.objects.link(r)
    boo(t, [r], 'INTERSECT'); v = diag(t)['cm3'] if t.data.polygons else 0; import bmesh
    bm = bmesh.new(); bm.from_mesh(t.data); v = bm.calc_volume(); bm.free(); bpy.data.objects.remove(t, do_unlink=True); return v
tudo = {**pecas, **mock}; ns = list(tudo); ruim = 0
bpy.context.view_layer.update()
for i, p in enumerate(ns):
    for q in ns[i + 1:]:
        v = inter(tudo[p], tudo[q])
        if v > 0.05: ruim += 1; print('COLIDE', p, q, round(v, 2), 'mm3')
print('COLISOES', ruim)
def cor(o, c):
    m = bpy.data.materials.new('m'); m.diffuse_color = (*c, 1); o.data.materials.clear(); o.data.materials.append(m)
cores = dict(moldura=(.03, .1, .45), grade=(.02, .02, .03), corpo=(.03, .1, .45), fundo=(.15, .17, .2), difusor=(.9, .92, .95), esp32=(.05, .4, .15), placa=(.75, .45, .1), usbc=(.6, .05, .05))
for n, o in tudo.items(): cor(o, cores.get(n, (.35, .35, .4) if 'matriz' in n else (.8, .8, .8)))
sc.render.engine = 'BLENDER_WORKBENCH'; s = sc.display.shading; s.light = 'STUDIO'; s.shadow_intensity = .2; s.color_type = 'MATERIAL'; s.show_cavity = True; s.show_shadows = True; s.show_object_outline = True
sc.render.resolution_x = 1300; sc.render.resolution_y = 1000; sc.world = bpy.data.worlds.new('w'); s.background_type = 'WORLD'; sc.world.color = (.85, .87, .9)
cam = bpy.data.objects.new('c', bpy.data.cameras.new('c')); sc.collection.objects.link(cam); sc.camera = cam; cam.data.type = 'ORTHO'; cam.data.clip_end = 5000
def foto(nome, de, alvo, esc):
    cam.location = Vector(alvo) + Vector(de).normalized() * 900; cam.rotation_euler = (-Vector(de)).to_track_quat('-Z', 'Y').to_euler(); cam.data.ortho_scale = esc
    sc.render.filepath = os.path.join(S, nome + '.png'); bpy.ops.render.render(write_still=True)
foto('montado', (-.6, .9, .9), (0, 0, -10), 290)
for n, o in tudo.items():
    o.location.z += {'moldura': 150, 'difusor': 110, 'grade': 70, 'corpo': 0, 'fundo': -90}.get(n, 30 if 'matriz' in n else -45 if n in ('esp32', 'placa') else 0)
foto('explodido', (-.7, -1, .55), (0, 0, 25), 520)
for n, o in tudo.items(): o.location.z = 0; o.hide_render = n in ('fundo',)
foto('por-dentro', (-.25, -.35, -1), (0, 0, -15), 260)
for n, o in tudo.items(): o.hide_render = n != 'fundo'
foto('fundo', (-.5, -.8, .9), (0, 0, -25), 270)
