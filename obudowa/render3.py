"""Podglądy obudowy v3 (rasteryzer C z tools/rast)."""
import math, os, sys, subprocess, numpy as np
from PIL import Image, ImageDraw, ImageFont
import obudowa3 as o, zlozenie3 as Z, stepload as SL
F = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'; FB = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
fnt = lambda s, b=False: ImageFont.truetype(FB if b else F, s)
RAST = '/home/claude/pixeldesk/obudowa/tools/rast'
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
        return np.c_[(Q[..., 0] - cx) * k + Wp / 2, -(Q[..., 1] - cy) * k + Hp / 2, Q[..., 2]] if Q.ndim > 1 else np.array([(Q[0] - cx) * k + Wp / 2, -(Q[1] - cy) * k + Hp / 2, Q[2]])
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
    return Image.fromarray(np.clip(img, 0, 255).astype(np.uint8)), proj, fit


def sel(f): return [p for p in PARTS if f(p)]
def lab(img, t, s=''):
    d = ImageDraw.Draw(img); d.text((30, 22), t, fill=(25, 25, 25), font=fnt(30, True))
    if s: d.text((30, 62), s, fill=(90, 90, 90), font=fnt(20))
    return img
out = sys.argv[1]; os.makedirs(out, exist_ok=True); NP = o.NP
noc = lambda p: p[4] not in ('cover',)
img, _, _ = render(PARTS, -28, 18, 1800, 1000); lab(img, f'DeskDots v3 – {NP} panele', 'widok z przodu').save(f'{out}/{NP}p_1_przod.png')
img, _, _ = render(sel(noc), 200, 18, 1800, 1000); lab(img, 'Wnętrze od tyłu (bez pokryw)', 'słupki, wspornik Matrix Portal, listwa z czujnikami').save(f'{out}/{NP}p_2_wnetrze.png')
if NP == 3:
    img, _, _ = render(PARTS, 180 + 20, 15, 1800, 1000); lab(img, 'Tył – pokrywy z kratką', 'na każdy panel elipsa z gradientem, symetrycznie').save(f'{out}/{NP}p_3_tyl.png')
    L = sel(lambda p: noc(p) and p[2][:, 0].min() < 180 and p[4] not in ('panel', 'plexi') and not p[0].startswith('slupek_2'))
    img, _, _ = render(L, 205, 30, 1600, 1100); lab(img, 'Lewy moduł od tyłu', 'Matrix Portal na wsporniku, INA260, hub, radar w kieszeni, gesty').save(f'{out}/{NP}p_4_lewy.png')
    Rt = sel(lambda p: noc(p) and p[2][:, 0].max() > o.W - 175 and p[4] not in ('panel', 'plexi', 'bar') and p[2][:, 1].min() < o.CHIN + 2)
    img, _, _ = render(Rt, 160, 35, 1600, 1100); lab(img, 'Prawy moduł – komora powietrza', 'SCD41, BME688, SHT40 pionowo w rowkach, wsuwane od tyłu').save(f'{out}/{NP}p_5_komora.png')
    E = sel(lambda p: p[0].startswith(('modul', 'plexi', 'slupek')) )
    img, _, _ = render(sel(lambda p: p[0].startswith(('modul_',)) ), 215, 20, 1800, 1000); lab(img, 'Same moduły od tyłu', 'bloki pod słupki w górnym pasie i w listwie, tuleje pokrywy w ścianach').save(f'{out}/{NP}p_6_moduly.png')
print('ok')
