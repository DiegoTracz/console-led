"""Console LED 16x16: caixa de mesa para 4 matrizes flexíveis WS2812B 8x8 e a eletrônica (v1, 17/dez/2026).

Peças, de cima para baixo:
- moldura: impressa com a face na mesa; segura o difusor e a grade;
- difusor: chapa fina impressa em branco, apoiada na grade (para acrílico de 3 mm: PARAMS difusor=(166.0, 3.0));
- grade: 16x16 células de 10 mm; a borda abraça as matrizes e centra tudo. Os rasgos embaixo livram os componentes;
- corpo: a chapa que recebe as matrizes (janelas para a solda e os fios) e as paredes do compartimento do circuito.
  Impresso com a chapa na mesa;
- fundo: tampa com as hastes que prendem a ESP32 e a placa perfurada nos berços do corpo.
As peças de teste (conector USB-C e grade 4x4 em quatro alturas) saem antes da caixa inteira.

Parafusos: 8 M3 x 12 autoatarraxantes (4 da chapa para a moldura, por dentro; 4 do fundo para o corpo).
Referencial (mm): X para a direita e Y para cima, vendo o jogo de frente; Z = 0 é a face onde colam as matrizes.
Medidas marcadas com (?) são estimadas: conferir com a peça na mão.
Uso: blender -b --python console_led.py   (ou exec no Blender, com PARAMS para mudar medidas)
"""
import bpy, bmesh, itertools, json, math, os, struct
import numpy as np

AQUI = os.path.dirname(os.path.abspath(globals().get('__file__')))
P = dict(
    n=16, passo=10.0, lado=184.0, raio=6.0, parede=2.4,
    chapa=3.0, vao=28.0, fundo=3.6,                     # vao = altura livre do circuito
    matriz_esp=0.7,                                     # (?) placa flexível + fita dupla-face
    grade_h=10.0, grade_parede=1.2, rasgo=(6.0, 1.2),   # rasgo (largura, altura) na base das paredes
    difusor=(166.0, 0.8), folga_xy=0.6, folga_z=0.3, bisel=1.6,
    janela=(8.0, 72.0, 8.0, 36.0),                      # (?) janela em cada matriz, a partir do canto inferior esquerdo
    furo_canto=86.0, furo_meio=85.6, rosca=2.6, passa=3.4, cabeca=6.4, cabeca_h=1.8,
    esp=(57.0, 25.9, 1.6), esp_antena=(6.4, 18.0),      # (?) a loja dá 63,39 x 25,94 com a antena, que passa da ponta da placa
    esp_y=60.0, esp_h=7.0,       # ESP32-S3 com os componentes virados para a chapa e os pinos para o fundo
    esp_usb=(24.0, 9.0),                                # (?) abertura para as duas USB-C
    perf=(60.0, 40.0, 1.6), perf_xy=(0.0, -18.0), perf_h=6.0,
    usbc=(13.9, 5.1), usbc_folga=0.3, usbc_x=-50.0, usbc_parede=1.6,   # furo de 14,2 x 5,4 para uma aba de 15,8 x 9,5; (?) espessura da parede: conferir no teste
    buzzer=(-60.0, -60.0), buzzer_d=12.0,               # (?) o buzzer entra de boca para baixo no anel do fundo
    pe=(11.0, 1.0),
    pasta=AQUI,
)
P.update(globals().get('PARAMS', {}))
M = P['lado'] / 2; A = P['n'] * P['passo'] / 2          # meio lado da caixa e meia área de LED
DM = (P['difusor'][0] + P['folga_xy']) / 2              # meio vão da moldura
GB = P['grade_h'] + P['matriz_esp']                     # altura da borda da grade
ZM = GB + P['difusor'][1] + P['folga_z'] + P['bisel']   # altura da moldura
ZC = -P['chapa']; ZB = ZC - P['vao']; ZF = ZB - P['fundo']


def obj_bm(bm, nome):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(nome); bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new(nome, me); bpy.context.scene.collection.objects.link(o)
    return o


def prisma(planta, z0, z1, nome='c', planta1=None):
    """sólido entre duas plantas convexas com o mesmo número de pontos"""
    bm = bmesh.new(); n = len(planta)
    a = [bm.verts.new((x, y, z0)) for x, y in planta]; b = [bm.verts.new((x, y, z1)) for x, y in (planta1 or planta)]
    bm.faces.new(a[::-1]); bm.faces.new(b)
    for i in range(n):
        bm.faces.new((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]))
    return obj_bm(bm, nome)


def caixa(x0, x1, y0, y1, z0, z1, nome='c'):
    return prisma([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], z0, z1, nome)


def redondo(m, r, seg=10):
    cs = [(m - r, m - r, 0), (r - m, m - r, 90), (r - m, r - m, 180), (m - r, r - m, 270)]
    return [(cx + r * math.cos(math.radians(g + 90 * k / seg)), cy + r * math.sin(math.radians(g + 90 * k / seg)))
            for cx, cy, g in cs for k in range(seg + 1)]


def cil(x, y, d, z0, z1, d1=None, seg=32):
    c = lambda q: [(x + q / 2 * math.cos(2 * math.pi * k / seg), y + q / 2 * math.sin(2 * math.pi * k / seg)) for k in range(seg)]
    return prisma(c(d), z0, z1, 'cil', c(d if d1 is None else d1))


def booleano(alvo, outros, op):
    for i, o in enumerate(outros):
        m = alvo.modifiers.new(f'b{i}', 'BOOLEAN'); m.operation = op; m.solver = 'MANIFOLD'; m.object = o
    novo = bpy.data.meshes.new_from_object(alvo.evaluated_get(bpy.context.evaluated_depsgraph_get())); velho = alvo.data
    alvo.modifiers.clear(); alvo.data = novo; bpy.data.meshes.remove(velho)
    for o in outros:
        bpy.data.objects.remove(o, do_unlink=True)
    return alvo


def celulas(n, altura, borda, base, nome, meia_fora):
    """grade de n x n células; base = quanto a borda desce além das paredes"""
    p = P['passo']; w = P['grade_parede'] / 2; a = n * p / 2; lr, hr = P['rasgo']
    o = caixa(-meia_fora, meia_fora, -meia_fora, meia_fora, 0, base + altura, nome)
    cortes = [caixa(-a + i * p + w, -a + (i + 1) * p - w, -a + j * p + w, -a + (j + 1) * p - w, -1, base + altura + 1)
              for i in range(n) for j in range(n)]
    if base:
        cortes.append(caixa(-a - borda, a + borda, -a - borda, a + borda, -1, base))
    e = a - 0.2 if base else a + 1
    for i in range(n):
        c = -a + (i + 0.5) * p
        cortes += [caixa(c - lr / 2, c + lr / 2, -e, e, -0.5, base + hr), caixa(-e, e, c - lr / 2, c + lr / 2, -0.5, base + hr)]
    return booleano(o, cortes, 'DIFFERENCE')


def cantos_furo():
    return [(sx * P['furo_canto'], sy * P['furo_canto']) for sx in (-1, 1) for sy in (-1, 1)]


def meios():
    f = P['furo_meio']
    return [(f, 0), (-f, 0), (0, f), (0, -f)]


def esp_x():
    """pontas da ESP32: o lado das USB encosta na parede direita"""
    x1 = M - P['parede'] - 0.5
    return x1 - P['esp'][0], x1


def moldura():
    o = prisma(redondo(M, P['raio']), 0, ZM - 1.2, 'moldura')
    booleano(o, [prisma(redondo(M, P['raio']), ZM - 1.2 - 0.01, ZM, 'ch', redondo(M - 1.2, P['raio'] - 1.2))], 'UNION')
    cortes = [caixa(-DM, DM, -DM, DM, -1, ZM - P['bisel']), caixa(-A, A, -A, A, -1, ZM + 1)]
    cortes += [cil(x, y, P['rosca'], -1, 11.0) for x, y in cantos_furo()]
    return booleano(o, cortes, 'DIFFERENCE')


def grade():
    return celulas(P['n'], P['grade_h'], 0.3, P['matriz_esp'], 'grade', P['difusor'][0] / 2)


def corpo():
    m, e = M - P['parede'], P['parede']
    o = prisma(redondo(M, P['raio']), ZB, 0, 'corpo')
    booleano(o, [prisma(redondo(m, P['raio'] - e), ZB - 1, ZC)], 'DIFFERENCE')
    soma = [caixa(x - 4, x + 4, y - 4, y + 4, ZB, ZC + 0.5) for x, y in meios()]
    # berço da placa perfurada: quatro cantos com apoio e guia
    (lx, ly, le), (cx, cy), h = P['perf'], P['perf_xy'], P['perf_h']; j = 0.3
    for sx, sy in itertools.product((-1, 1), (-1, 1)):
        X, Y = cx + sx * (lx / 2 + j), cy + sy * (ly / 2 + j)
        ap = lambda a, b, s, q: sorted((q - s * a, q + s * b))
        soma.append(caixa(*ap(3.5, 1.8, sx, X), *ap(2.5, 1.8, sy, Y), ZC - h, ZC + 0.5))
        soma.append(caixa(*ap(0, 1.8, sx, X), *ap(6, 1.8, sy, Y), ZC - h - le, ZC + 0.5))
        soma.append(caixa(*ap(6, 1.8, sx, X), *ap(0, 1.8, sy, Y), ZC - h - le, ZC + 0.5))
    # berço da ESP32: guias nas laterais e na ponta da antena; a ponta das USB encosta na parede
    x0, x1 = esp_x(); lx, ly, le = P['esp']; h = P['esp_h']; cy = P['esp_y']
    for sy in (-1, 1):
        Y = cy + sy * (ly / 2 + j)
        lad = lambda a, b: sorted((Y - sy * a, Y + sy * b))
        soma.append(caixa(x0 - j - 1.8, x0 + 3.2, *lad(2.3, 1.8), ZC - h, ZC + 0.5))
        soma.append(caixa(x1 - 3.2, M - 1, *lad(2.3, 1.8), ZC - h, ZC + 0.5))
        soma.append(caixa(x0 - j - 1.8, x0 + 8, *lad(0, 1.8), ZC - h - le, ZC + 0.5))
        soma.append(caixa(x1 - 8, M - 1, *lad(0, 1.8), ZC - h - le, ZC + 0.5))
        soma.append(caixa(x0 - j - 1.8, x0 - j, *lad(3, 1.8), ZC - h - le, ZC + 0.5))
    booleano(o, soma, 'UNION')
    cortes = []
    a0, a1, b0, b1 = P['janela']
    for tx, ty in itertools.product((-A, 0), (-A, 0)):
        cortes.append(caixa(tx + a0, tx + a1, ty + b0, ty + b1, ZC - 1, 1))
    cortes += [cil(x, y, P['passa'], ZC - 1, 1) for x, y in cantos_furo()]
    cortes += [cil(x, y, P['rosca'], ZB - 1, ZB + 11) for x, y in meios()]
    uw, uh = P['esp_usb']; zc = ZC - h + 1.6
    cortes.append(caixa(M - 4, M + 1, cy - uw / 2, cy + uw / 2, zc - uh / 2, min(zc + uh / 2, ZC - 0.4)))
    f = P['usbc_folga']; w, hh = P['usbc'][0] + f, P['usbc'][1] + f; x = P['usbc_x']; zu = ZC - P['vao'] / 2
    cortes.append(caixa(x - w / 2, x + w / 2, M - 4, M + 1, zu - hh / 2, zu + hh / 2))
    cortes.append(caixa(x - w / 2 - 4, x + w / 2 + 4, M - P['parede'] - 1, M - P['usbc_parede'], zu - hh / 2 - 4, zu + hh / 2 + 4))
    # marcas rasas do centro para colar as matrizes
    for s in (-1, 1):
        cortes += [caixa(-0.4, 0.4, *sorted((s * 38, s * A)), -0.3, 1), caixa(*sorted((s * 74, s * A)), -0.4, 0.4, -0.3, 1)]
    return booleano(o, cortes, 'DIFFERENCE')


def fundo():
    o = prisma(redondo(M, P['raio']), ZF, ZB, 'fundo'); fg = 0.3
    soma = []
    (lx, ly, le), (cx, cy), h = P['perf'], P['perf_xy'], P['perf_h']
    for sx, sy in itertools.product((-1, 1), (-1, 1)):
        X, Y = cx + sx * lx / 2, cy + sy * ly / 2
        soma.append(caixa(*sorted((X - sx * 3, X + sx * 2)), *sorted((Y - sy * 3, Y + sy * 2)), ZB - 0.5, ZC - h - le - fg))
    x0, x1 = esp_x(); lx, ly, le = P['esp']; h = P['esp_h']
    for sy in (-1, 1):
        Y = P['esp_y'] + sy * ly / 2; ys = sorted((Y - sy * 3.5, Y + sy * 2))
        soma.append(caixa(x0 - 2, x0 + 2.8, *ys, ZB - 0.5, ZC - h - le - fg))
        soma.append(caixa(x1 - 2.8, x1, *ys, ZB - 0.5, ZC - h - le - fg))
    bx, by = P['buzzer']; soma.append(cil(bx, by, P['buzzer_d'] + 3.6, ZB - 0.5, ZB + 5, seg=64))
    booleano(o, soma, 'UNION')
    cortes = [cil(x, y, P['passa'], ZF - 1, ZB + 1) for x, y in meios()]
    cortes += [cil(x, y, P['cabeca'], ZF - 0.01, ZF + P['cabeca_h']) for x, y in meios()]
    d, pr = P['pe']; cortes += [cil(sx * 76, sy * 76, d, ZF - 1, ZF + pr) for sx in (-1, 1) for sy in (-1, 1)]
    cortes.append(cil(bx, by, P['buzzer_d'] + 0.4, ZB, ZB + 6, seg=64)); cortes += [cil(bx + 4 * i, by + 4 * k, 2.2, ZF - 1, ZB + 1, seg=12) for i in (-1, 0, 1) for k in (-1, 0, 1)]
    cortes += [caixa(20 + 7 * i, 23 + 7 * i, -72, -50, ZF - 1, ZB + 1) for i in range(6)]
    return booleano(o, cortes, 'DIFFERENCE')


def teste_usbc():
    """três recortes (folga 0, 0,3 e 0,6) em três espessuras de parede (1,2, 1,6 e 2,4)"""
    o = caixa(0, 75, 0, 48, 0, 2.4, 'teste-usbc'); w, h = P['usbc']; cortes = []
    for k, esp in enumerate((1.2, 1.6, 2.4)):
        if esp < 2.4:
            cortes.append(caixa(-1, 76, k * 16 + 1, k * 16 + 15, esp, 4))
        for i, f in enumerate((0, 0.3, 0.6)):
            x, y = 13 + i * 24.5, k * 16 + 8
            cortes.append(caixa(x - (w + f) / 2, x + (w + f) / 2, y - (h + f) / 2, y + (h + f) / 2, -1, 5))
    return booleano(o, cortes, 'DIFFERENCE')


def teste_grade(h):
    return celulas(4, h, 0, 0, f'teste-grade-{int(h)}mm', 20.6)


def difusor():
    a = P['difusor'][0] / 2
    return caixa(-a, a, -a, a, GB, GB + P['difusor'][1], 'difusor')


def teste_difusor():
    """quatro chapinhas para pôr sobre a grade de teste; os dentes na borda contam: 1 = 0,4; 2 = 0,6; 3 = 0,8; 4 = 1,0 mm"""
    o = None
    for k, e in enumerate((0.4, 0.6, 0.8, 1.0)):
        x = (k % 2) * 46; y = (k // 2) * 46
        c = booleano(caixa(x, x + 41.2, y, y + 41.2, 0, e, 'teste-difusor'),
                     [caixa(x + 5 + 5 * i, x + 7 + 5 * i, y - 1, y + 0.5, -1, 3) for i in range(k + 1)], 'DIFFERENCE')
        o = c if o is None else booleano(o, [c], 'UNION')
    o.name = 'teste-difusor'
    return o


def diagnostico(o):
    bm = bmesh.new(); bm.from_mesh(o.data); ab = sum(not e.is_manifold for e in bm.edges); vol = bm.calc_volume()
    vistos = set(); cascas = 0
    for v in bm.verts:
        if v in vistos:
            continue
        cascas += 1; pilha = [v]
        while pilha:
            a = pilha.pop()
            if a in vistos:
                continue
            vistos.add(a); pilha += [e.other_vert(a) for e in a.link_edges]
    bm.free(); return dict(arestas_abertas=ab, cascas=cascas, cm3=round(vol / 1000, 1))


def exportar(o, caminho, virar):
    me = o.data; me.calc_loop_triangles()
    v = np.array([q.co[:] for q in me.vertices])
    if virar:
        v = v * (1, -1, -1)
    v -= v.min(0)
    with open(caminho, 'wb') as fh:
        fh.write(b'console led 16x16'.ljust(80)); fh.write(struct.pack('<I', len(me.loop_triangles)))
        for t in me.loop_triangles:
            a, b, c = v[list(t.vertices)]; n = np.cross(b - a, c - a); k = np.linalg.norm(n); n = n / k if k else n
            fh.write(struct.pack('<12fH', *n, *a, *b, *c, 0))
    return [round(float(x), 1) for x in v.max(0)]


def gerar():
    """(objeto, virar para a mesa)"""
    ps = [(moldura(), True), (grade(), True), (corpo(), True), (fundo(), False), (difusor(), False),
          (teste_usbc(), False), (teste_difusor(), False)]
    ps += [(teste_grade(h), True) for h in (6, 8, 10, 12)]
    return ps


if __name__ == '__main__' or globals().get('EXPORTAR'):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for o, virar in gerar():
        d = exportar(o, os.path.join(P['pasta'], f'console-led-{o.name}.stl'), virar)
        print('PECA', o.name, json.dumps(dict(dim=d, **diagnostico(o))))
