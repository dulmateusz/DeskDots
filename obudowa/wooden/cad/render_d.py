"""Podglądy DeskDots Drewniany v1.0 (rasteryzer C z tools/rast). Użycie: DD_NP=3 python3 render_d.py ../podglady"""
import math, os, sys, subprocess, numpy as np
from PIL import Image, ImageDraw, ImageFont
import drewniany as o, zlozenie_d as Z, stepload as SL
F = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'; FB = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
fnt = lambda s, b=False: ImageFont.truetype(FB if b else F, s)
RAST = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'tools', 'rast')   # gcc -O3 -o tools/rast tools/rast.c
def mm(m):
    g = m.to_mesh(); return np.asarray(g.vert_properties)[:, :3].astype(float), np.asarray(g.tri_verts).astype(int)
PARTS = []
for n, c, m, lab in Z.housing_parts():
    V, Fc = mm(m); PARTS.append((n, c, V, Fc, lab))
for n, st, (w, h, t, comp), M, lab in Z.BOARDS:
    if st: V, Fc = SL.mesh(SL.load(Z.DL + st), 0.12)
    else: V, Fc = mm(Z.box_board(w, h, t, comp, lab))
    V = (np.c_[V, np.ones(len(V))] @ M.T)[:, :3]
    PARTS.append((n, Z.BC.get(lab, (0.08, 0.22, 0.5)), V, Fc, 'board'))
BGI = None
def view(az, el):
    a, e = math.radians(az), math.radians(el)
    Ry = np.array([[math.cos(a), 0, math.sin(a)], [0, 1, 0], [-math.sin(a), 0, math.cos(a)]])
    Rx = np.array([[1, 0, 0], [0, math.cos(e), -math.sin(e)], [0, math.sin(e), math.cos(e)]])
    return Rx @ Ry
def render(parts, az, el, Wp, Hp, pad=40, light=(-0.35, 0.55, -0.75), fit=None):
    R = view(az, el); C = np.array([o.W / 2, o.H / 2, o.D / 2])
    allV = np.vstack([p[2] for p in parts]); P = (allV - C) @ R.T
    if fit is None:
        sx = (P[:, 0].max() - P[:, 0].min()); sy = (P[:, 1].max() - P[:, 1].min())
        k = min((Wp - 2 * pad) / sx, (Hp - 2 * pad) / sy); cx = (P[:, 0].max() + P[:, 0].min()) / 2; cy = (P[:, 1].max() + P[:, 1].min()) / 2
        fit = (k, cx, cy)
    k, cx, cy = fit
    def proj(X):
        Q = (np.asarray(X, float) - C) @ R.T
        return np.c_[-(Q[..., 0] - cx) * k + Wp / 2, -(Q[..., 1] - cy) * k + Hp / 2, Q[..., 2]] if Q.ndim > 1 else np.array([-(Q[0] - cx) * k + Wp / 2, -(Q[1] - cy) * k + Hp / 2, Q[2]])   # x odbite: układ prawoskrętny (z przodu lewa = lewa)
    L = np.array(light); L /= np.linalg.norm(L); T = []; Cc = []
    for n, c, V, Fc, lab in parts:
        S = proj(V); tri = S[Fc]; W3 = ((V - C) @ R.T)[Fc]
        nr = np.cross(W3[:, 1] - W3[:, 0], W3[:, 2] - W3[:, 0]); nr /= (np.linalg.norm(nr, axis=1)[:, None] + 1e-12)
        sh = 0.55 + 0.45 * np.abs(nr @ L)
        T.append(tri.reshape(-1, 9)); Cc.append(np.outer(sh, c))
    T = np.vstack(T).astype(np.float32); Cc = np.vstack(Cc).astype(np.float32)
    with open('/tmp/r_in.bin', 'wb') as f: f.write(np.int32(len(T)).tobytes()); f.write(T.tobytes()); f.write(Cc.tobytes())
    subprocess.run([RAST, str(Wp), str(Hp), '/tmp/r_in.bin', '/tmp/r_img.bin', '/tmp/r_z.bin'], check=True)
    img = np.fromfile('/tmp/r_img.bin', np.uint8).reshape(Hp, Wp, 3).astype(np.int16); Zb = np.fromfile('/tmp/r_z.bin', np.float32).reshape(Hp, Wp)
    bg = Zb > 1e29; Zf = np.where(bg, np.nan, Zb)
    dz = np.zeros_like(Zb);
    for sh_ in ((0, 1), (1, 0)):
        Z2 = np.roll(Zf, sh_, axis=(0, 1)); d = np.abs(Zf - Z2); dz = np.maximum(dz, np.nan_to_num(d, nan=50))
    edge = ((dz > 2.5 / max(k, 0.1) * 1.2) & ~bg & ~np.roll(bg, 1, 0) & ~np.roll(bg, 1, 1)) | ((bg ^ np.roll(bg, 1, 0)) | (bg ^ np.roll(bg, 1, 1)))
    img[edge] = (img[edge] * 0.45).astype(np.int16)
    if BGI is not None: img[bg & ~edge] = BGI(Wp, Hp)[bg & ~edge]
    return Image.fromarray(np.clip(img, 0, 255).astype(np.uint8)), proj, fit


# ---------- kolory według funkcji ----------
YEL, ORG, BLU, PUR = (0.95, 0.72, 0.05), (0.96, 0.50, 0.12), (0.16, 0.42, 0.85), (0.55, 0.30, 0.70)
MODC = {'lewy': (0.95, 0.95, 0.93), 'srodkowy': (0.88, 0.93, 0.97), 'prawy': (0.95, 0.95, 0.93)}
def recolor(p):
    n, c, V, Fc, lab = p
    if n.startswith('modul_'): c = MODC[n.split('_')[1]]
    elif n.startswith('pokrywa_'): c = (0.80, 0.80, 0.78)
    elif n.startswith('slupek'): c = YEL
    elif n.startswith('wspornik'): c = ORG
    elif n.startswith('plexi'): c = (0.13, 0.13, 0.15)
    elif n.startswith('panel'): c = (0.10, 0.10, 0.12)
    elif n.startswith('podstawa'): c = (0.30, 0.30, 0.32)
    elif n.startswith('rama'): c = {'rama_dol': (0.80, 0.60, 0.38), 'rama_gora': (0.80, 0.60, 0.38)}.get(n, (0.76, 0.56, 0.35))
    elif n.startswith('kolek'): c = (0.85, 0.15, 0.15)
    elif n.startswith('popychacz'): c = ORG
    elif n.startswith(('listewka', 'grzebien')): c = ORG
    elif n.startswith('pianka'): c = (0.15, 0.15, 0.15)
    elif lab == 'board' and n != 'Matrix_Portal_S3':
        c = {'LD2410C_radar': PUR, 'INA260_pobor_pradu': (0.10, 0.55, 0.45), 'hub_STEMMA_QT_5x': (0.20, 0.20, 0.55)}.get(n, BLU)
    return (n, c, V, Fc, lab)
P = [recolor(p) for p in PARTS]
def bg_fn(Wp, Hp):
    y = np.linspace(0, 1, Hp)[:, None, None]; x = np.linspace(0, 1, Wp)[None, :, None]
    a = np.array([247, 246, 242]); b = np.array([233, 231, 223])
    g = a * (1 - 0.6 * y - 0.4 * x) + b * (0.6 * y + 0.4 * x)
    g = np.broadcast_to(g, (Hp, Wp, 3)).copy()
    for i in range(0, Wp, 36):       # delikatne kropki jak na tapetach
        for j in range(0, Hp, 36): g[j:j + 3, i:i + 3] = g[j:j + 3, i:i + 3] - 9
    return g.astype(np.int16)
BGI = bg_fn
def sel(f): return [p for p in P if f(p)]
def title(img, t, s=''):
    d = ImageDraw.Draw(img)
    for k, col in enumerate([(242, 184, 0), (160, 160, 160), (242, 184, 0), (160, 160, 160), (242, 184, 0), (160, 160, 160)]):
        cx, cy = 34 + (k % 3) * 14, 30 + (k // 3) * 14; d.ellipse([cx - 5, cy - 5, cx + 5, cy + 5], fill=col if (k % 3 + k // 3) % 2 == 0 else (160, 160, 160))
    d.text((84, 18), t, fill=(25, 25, 25), font=fnt(30, True))
    if s: d.text((84, 58), s, fill=(100, 100, 100), font=fnt(19))
    return img
LEG = [('drewno', (0.80, 0.60, 0.38)), ('podstawa', (0.30, 0.30, 0.32)), ('moduł skrajny', MODC['lewy']), ('moduł środkowy', MODC['srodkowy']), ('słupki (wyjmowane)', YEL), ('wspornik / popychacze', ORG),
       ('plexi', (0.13, 0.13, 0.15)), ('czujniki', BLU), ('radar', PUR), ('INA260', (0.10, 0.55, 0.45)), ('pokrywy', (0.80, 0.80, 0.78)), ('kołki', (0.85, 0.15, 0.15))]
def legend(img):
    d = ImageDraw.Draw(img); Wp, Hp = img.size; x = 30; y = Hp - 44
    for n, c in LEG:
        col = tuple(int(v * 255) for v in c); d.rounded_rectangle([x, y, x + 22, y + 22], 5, fill=col, outline=(120, 120, 120))
        d.text((x + 30, y + 1), n, fill=(60, 60, 60), font=fnt(17)); x += 44 + d.textlength(n, font=fnt(17))
    return img
def explode(parts, k=1.0):
    out = []
    for n, c, V, Fc, lab in parts:
        dz = dy = 0.0
        if n.startswith('pokrywa'): dz = 70
        elif n.startswith(('slupek', 'wspornik', 'Matrix')): dz = 40
        elif n.startswith('panel'): dz = 18
        elif n.startswith('plexi'): dz = -70
        elif n.startswith('tasma'): dz = -40
        elif n.startswith('rama'): dz = -150
        elif n.startswith('podstawa'): dy, dz = -70, -150
        elif n.startswith('plaskownik'): dy, dz = -45, -150
        elif n.startswith('popychacz'): dz = 0
        elif lab == 'cable': continue
        out.append((n, c, V + np.array([0, dy, dz * k]), Fc, lab))
    return out
out = sys.argv[1]; os.makedirs(out, exist_ok=True); NP = o.NP; T = f'DeskDots Drewniany v1.0 – {NP} panele'
noc = lambda p: p[4] != 'cover'
def shot(parts, az, el, nm, t, sub, sz=(1800, 1050)):
    img, _, _ = render(parts, az, el, *sz, pad=100); title(img, t, sub); (legend(img) if sz[0] > 1700 else img).save(f'{out}/{NP}p_{nm}.png')
WD = [p for p in P if p[4] in ('wood', 'btn') or p[0].startswith('podstawa') or p[4] == 'steel']
shot(P, 28, -16, '1_przod', T, 'rama z litego drewna, jedna płyta plexi, podstawa wysunięta 15 mm')
shot(sel(noc), 200, -20, '2_wnetrze', T, 'wnętrze od tyłu, bez pokryw')
shot(P, 205, -14, '3_tyl', T, 'tył z pokrywami')
shot(explode(P), 32, -20, '4_rozlozony', T, 'widok rozłożony')
shot(P, 0, 62, '5_spod', T, 'spód: wkręty M3 × 25 od dołu, podkładki gumowe, szczeliny powietrza dla czujników')
def crop(parts, lo, hi):
    r = []
    for n, c, V, Fc, l in parts:
        ce = V[Fc].mean(1); k = ((ce > lo) & (ce < hi)).all(1)
        if k.any(): u, inv = np.unique(Fc[k], return_inverse=True); r.append((n, c, V[u], inv.reshape(-1, 3), l))
    return r
box_ = o.box(o.W - 90, -30, -30, o.W + 20, 260, 60)
Vb = []
for n, c, m, lab in Z.housing_parts():
    q = m ^ box_
    if q.volume() > 0.01 and lab != 'cable': V, Fc = mm(q); Vb.append(recolor((n, c, V, Fc, lab)))
for p in P:
    if p[4] == 'board' and p[2][:, 0].min() > o.W - 90: Vb.append(p)
shot(Vb, 58, -12, '6_przyciski', T, 'lewy bok: przyciski przechodzą przez drewno', (1300, 1400))
cut = o.box(o.XB[1] + 4 - 60, -30, -30, o.XB[1] + 4, 260, 60); Vc = []
for n, c, m, lab in Z.housing_parts():
    q = m ^ cut
    if q.volume() > 0.01 and lab != 'cable': V, Fc = mm(q); Vc.append(recolor((n, c, V, Fc, lab)))
shot(Vc, 90, 0, '7_przekroj', T, 'przekrój: rama, plexi, taśma, panel, słupek, pokrywa, podstawa z płaskownikiem', (1000, 1600))
print('ok')
