"""DeskDots – druga wersja lewej pokrywy: gniazdo zasilania XT60E-M zamiast wycięcia na przewód. Ta sama dla trzech obudów.
python3 gniazdo_xt60.py standard|ribbed|wooden   (DD_NP = 2 albo 3)   albo: python3 gniazdo_xt60.py probka
Gniazdo: Amass XT60E-M, ok. 27.1 × 12.1 mm, otwory M2.5 co 20.5 mm (sklepy podają różnie, dlatego otwory są podłużne i jest próbka)."""
import importlib, os, sys
T = os.path.dirname(os.path.abspath(__file__)); K = sys.argv[1] if len(sys.argv) > 1 else 'standard'
MOD = {'standard': ('obudowa3', 'zlozenie3'), 'ribbed': ('ryflowany', 'zlozenie_r'), 'wooden': ('drewniany', 'zlozenie_d')}
sys.path.insert(0, os.path.join(T, '..', K if K in MOD else 'standard', 'cad'))
import numpy as np, manifold3d as m3d
o = importlib.import_module(MOD.get(K, MOD["standard"])[0]); m3d = getattr(o, "m3d", m3d); box, cyl = o.box, o.cyl
_n = round((o.XL(94.0) - o.XB[-2]) / o.GX - .5) + .5; XC, YC = o.XB[-2] + _n * o.GX, 19.0                     # środek gniazda: od lewego boku (z przodu) i od spodu
OPEN, HOLE, SLOT, SR = (16.8, 9.0), 20.5, 0.8, 1.45   # okno na wtyczkę, rozstaw śrub, luz otworów na boki, promień
ENV = (27.1, 12.1, 16.7 + 6.0 + 8.0)          # miejsce w środku: gniazdo, luty, zagięcie przewodów
FONT = {'5': ('11111', '10000', '11110', '00001', '00001', '10001', '01110'), 'V': ('10001', '10001', '10001', '10001', '10001', '01010', '00100'), ' ': ('00',) * 7}
def cuts(xc, yc, z0, z1):
    """otwory gniazda i napis 5 V z kropek (0.6 mm), czytany od tyłu; z1 = zewnętrzna strona"""
    a, b = OPEN; c = m3d.Manifold.batch_hull([cyl('z', (xc + i * (a / 2 - 1), yc + j * (b / 2 - 1)), z0 - 1, z1 + 1, 1.0, 24) for i in (-1, 1) for j in (-1, 1)])
    c = c + m3d.Manifold.batch_hull([cyl('z', (xc + i * (a / 2 + .2), yc + j * (b / 2 + .2)), z1 - .01, z1 + .01, .5, 16) for i in (-1, 1) for j in (-1, 1)] + [cyl('z', (xc + i * (a / 2 - 1), yc + j * (b / 2 - 1)), z1 - .8, z1 - .79, 1.0, 16) for i in (-1, 1) for j in (-1, 1)])
    for s in (-1, 1): c = c + m3d.Manifold.batch_hull([cyl('z', (xc + s * HOLE / 2 + d, yc), z0 - 1, z1 + 1, SR, 24) for d in (-SLOT, SLOT)])
    p, x = 1.0, 0.0; W = 5 + 1.5 + 5
    for ch, ox in (('5', 0.0), ('V', 6.5)):
        for r, row in enumerate(FONT[ch]):
            for k, v in enumerate(row):
                if v == '1': c = c + cyl('z', (xc + (ox + k - W / 2 + .5) * p, yc + 13.2 - r * p), z1 - .6, z1 + 1, .42, 12)
    return c
def cover():
    D, B, W, H = o.D, o.BACK, o.W, o.H
    plate = o.body(D - B, D) if hasattr(o, 'body') else (o.rbox(0, 0, 0, W, H, D + o.R, o.R) - box(-1, -1, -1, W + 1, H + 1, D - B)) ^ box(-1, -1, -1, W + 1, H + 1, D)
    zone = box(XC - 3.5 * o.GX, 5.0, D - B, XC + 3.5 * o.GX, H / 2 - 13 * o.GY, D) + box(o.PWR_X - 5.2, -2, D - B, o.PWR_X + 5.2, 9.0, D)     # pełny materiał wokół gniazda i w miejscu dawnego wycięcia
    c = o.back_cover() + (plate ^ zone)
    c = c + (box(o.PWR_X - 5.1, o.WALL + .4, D - B - 2, o.PWR_X + 5.1, o.WALL + 2.4, D - B + .1))                # brakujący kawałek rantu
    return (c - cuts(XC, YC, D - B, D)) ^ box(o.SPLITS[-1], -9, -9, W + 9, H + 20, D + 30)
def envelope(): z = o.D - o.BACK; return box(XC - ENV[0] / 2, YC - ENV[1] / 2, z - ENV[2], XC + ENV[0] / 2, YC + ENV[1] / 2, z - .02)
def sample(): return o.rprism(0, 0, 38, 30, 3.0, 0, o.BACK) - cuts(19.0, 12.0, 0, o.BACK)
def save(m, p):
    import trimesh
    g = m.to_mesh(); t = trimesh.Trimesh(np.asarray(g.vert_properties)[:, :3], np.asarray(g.tri_verts)); os.makedirs(os.path.dirname(p), exist_ok=True); t.export(p)
    print(os.path.relpath(p, T), np.round(t.bounds[1] - t.bounds[0], 1), 'szczelna:', t.is_watertight, 'części:', len(m.decompose()), 'obj.', round(m.volume() / 1000, 1), 'cm3')
if __name__ == '__main__':
    if K == 'probka': save(sample(), os.path.join(T, 'probka_gniazda_XT60.stl')); sys.exit()
    save(cover(), os.path.join(T, '..', K, 'stl', f'{o.NP}_panele', 'pokrywa_lewy_gniazdo_XT60.stl'))
