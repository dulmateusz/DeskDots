"""DeskDots – obudowa v3.1 (modułowa: 2 albo 3 panele).
v3 → v3.1 (POPRAWKI_CAD.md pkt 15–34, 36):
- układ odwrócony tak, żeby z przodu lewa strona była lewą: elektronika (Matrix Portal, INA260, hub, radar, gesty) po LEWEJ patrząc z przodu,
  komora powietrza + logo z 6 otworów + czujnik światła po PRAWEJ (dół-prawy róg); bez napisu (pkt 21, 27);
- kropki (Dots) zamiast plastra miodu: pokrywy (półton), dno komory, bok, wyloty listwy – pełne, symetryczne (pkt 19, 20, 23, 24);
- czujniki powietrza: prowadnice górne przód+tył płytki, listewka blokująca przykręcana na dole (pkt 18, 30);
- popychacze przycisków w grzebieniu wspornika MP (pkt 15), bez otworu USB (pkt 16), zasilanie od tyłu wycięciem w pokrywie (pkt 17);
- bloki słupków w listwie podniesione pod półkę – bok komory wolny (pkt 26); okienka APDS/TSL Ø7 z zaokrągleniem, symetrycznie (pkt 25);
- uchwyty na opaski w listwie (pkt 33), uszy na ścianę na pokrywach (pkt 34), wgłębienie na naklejkę, nóżki proste i pochylone z gniazdami na podkładki (pkt 31),
  luz na piankę przy plexi (pkt 36), taśmy HUB75 płaskie (pkt 29).
Układ współrzędnych: x rośnie w prawo PATRZĄC OD TYŁU (z przodu w lewo), y w górę, z w głąb (czoło z = 0, tył z = D). Liczba paneli: DD_NP (2 albo 3)."""
import math, os, numpy as np
import manifold3d as m3d

PW = 160.0
NP = int(os.environ.get('DD_NP', '3'))
SIDE, TOP, CHIN = 12.0, 12.0, 38.0
W = 2 * SIDE + NP * PW
H = CHIN + PW + TOP
D = 50.0
R = 8.0
WALL = 2.6
LIP = 2.4
PLX = 3.0
FOAM = 1.0                        # pianka EPDM 1,5 mm ściśnięta do ~1 mm między plexi a ramą panelu
PZ0 = WALL + PLX + FOAM           # czoło paneli (6,6)
PT = 13.0                         # grubość panelu (zmierz!)
PB = PZ0 + PT
BACK = 3.0
X0 = SIDE
XB = [X0 + k * PW for k in range(NP + 1)]
SPLITS = tuple(XB[1:-1])
BAR_HW, BAR_Z = 13.0, (PB, PB + 10.0)
TAB_Z = (BAR_Z[1], BAR_Z[1] + 4.0)
BLK_HW = 15.0
TOPB_Y = (CHIN + PW + 0.5, H - WALL + 0.5)
CHB_Y = (29.5, CHIN - 2.0 + 0.3)                    # blok w listwie tuż pod półką – boki listwy wolne (pkt 26)
TOPB_YC, CHB_YC = (TOPB_Y[0] + H - WALL) / 2, 33.0
SHELF = (CHIN - 2.0, CHIN)
PANEL_SCREWS = [(9.0, 37.5), (151.0, 37.5), (9.0, 122.5), (151.0, 122.5)]

def box(x0, y0, z0, x1, y1, z1): return m3d.Manifold.cube([x1 - x0, y1 - y0, z1 - z0]).translate([x0, y0, z0])
def cyl(ax, c, a0, a1, r, n=40, r1=None):
    r1 = r if r1 is None else r1
    m = m3d.Manifold.cylinder(a1 - a0, r, r1, n)
    if ax == 'z': return m.translate([c[0], c[1], a0])
    if ax == 'x': return m.rotate([0, 90, 0]).translate([a0, c[0], c[1]])
    if ax == 'y': return m.rotate([-90, 0, 0]).translate([c[0], a0, c[1]])
def rbox(x0, y0, z0, x1, y1, z1, r, n=24):
    s = m3d.Manifold.sphere(r, n); P = []
    for x in (x0 + r, x1 - r):
        for y in (y0 + r, y1 - r):
            for z in (z0 + r, z1 - r): P.append(s.translate([x, y, z]))
    return m3d.Manifold.batch_hull(P)
def U(lst):
    lst = [m for m in lst if m is not None]
    return m3d.Manifold.batch_boolean(lst, m3d.OpType.Add) if lst else None
def XL(d): return W - d              # odległość od LEWEJ krawędzi patrząc z przodu -> x

# ---------- kropki ----------
def dot_grid(u0, u1, v0, v1, pitch=4.5, r=1.5, avoid=None):
    """siatka kropek symetryczna względem środka prostokąta; tylko pełne kropki (w całości w polu i poza 'avoid')"""
    uc, vc = (u0 + u1) / 2, (v0 + v1) / 2; out = []
    nu = int(((u1 - u0) / 2 - r) // pitch); nv = int(((v1 - v0) / 2 - r) // pitch)
    for i in range(-nu, nu + 1):
        for j in range(-nv, nv + 1):
            u, v = uc + i * pitch, vc + j * pitch
            if avoid and any(a0 - r - 0.6 < u < a1 + r + 0.6 and b0 - r - 0.6 < v < b1 + r + 0.6 for a0, b0, a1, b1 in avoid): continue
            out.append((u, v, r))
    return out
def halftone(uc, vc, rad, pitch=5.0, rmax=1.9, rmin=0.8):
    out = []; n = int(rad // pitch)
    for i in range(-n, n + 1):
        for j in range(-n, n + 1):
            d = math.hypot(i * pitch, j * pitch) / rad
            if d > 1: continue
            r = rmax - (rmax - rmin) * d ** 1.4
            if r >= rmin: out.append((uc + i * pitch, vc + j * pitch, r))
    return out
def dots_cut(dots, ax, a0, a1, n=16):
    return U([cyl(ax, (u, v), a0, a1, r, n) for u, v, r in dots])

# ---------- rozmieszczenie (od końców – identyczne dla 2 i 3 paneli) ----------
LD_C = (XL(70.0), CHIN / 2)                   # radar – lewa listwa (z przodu)
APDS_C = (XL(125.0), CHIN / 2)                # gesty – lewa
TSL_C = (125.0, CHIN / 2)                     # światło – prawa, symetrycznie do APDS (pkt 25)
WIN_R = 3.5                                   # okienka Ø7, zaokrąglenie 1 mm
AIR_X = (WALL, 92.0)                          # komora powietrza – prawy koniec listwy (z przodu)
AX1 = AIR_X[1]                                # przegroda: x 90,2–92
FOOT_X = (100.0, W - 100.0)
SIZES = {'apds': (25.4, 17.78), 'tsl': (19.05, 16.51), 'ld': (22.0, 16.0), 'bme': (25.4, 17.78), 'sht': (25.4, 17.78), 'scd': (25.4, 22.86), 'hub': (25.4, 17.78), 'ina': (22.86, 22.86)}
H4 = [(2.54, 2.54), (2.54, 15.24), (22.86, 2.54), (22.86, 15.24)]
HOLES = {'apds': H4, 'hub': H4, 'tsl': [(2.54, 13.97), (16.51, 13.97)], 'ina': [(2.54, 20.32), (20.32, 20.32)]}
INA_REST = [(5.0, 6.5), (17.86, 6.5)]
FLAT_H0 = 4.0
FLAT = [('hub', XL(128.0 + 25.4), 14.0), ('ina', XL(28.0 + 22.86), 10.0)]
# czujniki powietrza pionowo; elementy w stronę +x (do przegrody); płytka z 8,0–33,4
VERT = [('scd', AX1 - 18.0), ('bme', AX1 - 38.0), ('sht', AX1 - 60.0)]
VERT_Z0, VERT_L = 8.0, 25.4
CLAMP_X = (AX1 - 28.0, )                      # słupek pod wkręt listewki blokującej (między BME a SCD)
# Matrix Portal S3 – układ liczony „przy x = 0” (jak w v3) i obracany o 180° wokół z na lewą stronę (z przodu)
MP_W, MP_H = 64.6, 44.5
MP_D = BAR_HW + XB[0] + 1.5                   # odległość lewej krawędzi płytki od ściany (26,5)
MP_Y0, MP_Z = CHIN + 70.0, PB + 12.0          # dół płytki, spód płytki
MP_BTN_Y = (18.5, 28.5, 38.5)
MP_HOLES = [(7.62, 15.88), (48.26, 15.88), (7.62, 35.56), (48.26, 35.56)]
def mp_T(p):  return (W - p[0], 2 * MP_Y0 + MP_H - p[1], p[2])
def mp_Tm(m): return m.rotate([0, 0, 180]).translate([W, 2 * MP_Y0 + MP_H, 0])
PWR_X = XL(40.0)                              # wycięcie na przewód zasilania w dolnej krawędzi pokrywy (pkt 17)
COVER_TOP = [x for i in range(NP) for x in (XB[i] + 40.0, XB[i] + 120.0)]
COVER_BOT = [x for x in COVER_TOP if x > AX1 + 6]
CT_R, CT_YT, CT_YB = 3.8, H - WALL - 3.0, WALL + 3.0
LOGO_C = (30.0, CHIN / 2)                     # 6 otworów Ø3,5 na wylot do komory (pkt 27)
LOGO_DOTS = [(LOGO_C[0] + (i - 1) * 5.6, LOGO_C[1] + (0.5 - j) * 5.6, 1.75) for j in range(2) for i in range(3)]
TIE_X = [float(x) for x in np.arange(AX1 + 30, W - 20, 48.0)]
STICKER = (64.0, 32.0)                        # naklejka (szer. × wys.) – wgłębienie 0,4 mm na pokrywie nad panelem lewym (z przodu)

def front_xy(k, c, lx, ly): w, h = SIZES[k]; return (c[0] + w / 2 - lx, c[1] - h / 2 + ly)
def flat_xz(x, z, d, lx, ly): return (x + lx, z + d - ly)

def bar_blocks():
    out = []
    for xb in XB:
        x0, x1 = max(WALL - 0.1, xb - BLK_HW), min(W - WALL + 0.1, xb + BLK_HW)
        out.append(box(x0, TOPB_Y[0], BAR_Z[0], x1, TOPB_Y[1], BAR_Z[1]))
        out.append(box(x0, CHB_Y[0], BAR_Z[0], x1, CHB_Y[1], BAR_Z[1]))
    return U(out)
def bar_block_holes():
    out = []
    for xb in XB:
        for dx in (-7.0, 7.0):
            x = xb + dx
            if not (WALL + 2.5 < x < W - WALL - 2.5): continue
            for y in (TOPB_YC, CHB_YC): out.append(cyl('z', (x, y), BAR_Z[1] - 6.0, BAR_Z[1] + 0.1, 2.0))
        if xb in SPLITS:
            for y in (TOPB_YC, CHB_YC): out.append(cyl('x', (y, BAR_Z[0] + 2.5), xb - 5.2, xb + 5.2, 1.6))
    return U(out)

def vert_parts():
    ridges, fins = [], []
    for k, x in VERT:
        bw, bh = SIZES[k]; ze = VERT_Z0 + VERT_L
        ridges += [box(x - 0.9 - 1.4, WALL - 0.1, VERT_Z0, x - 0.9, WALL + 2.5, ze),
                   box(x + 0.9, WALL - 0.1, VERT_Z0, x + 0.9 + 1.4, WALL + 2.5, ze),
                   box(x - 2.3, WALL - 0.1, VERT_Z0 - 1.6, x + 2.3, WALL + 2.5, VERT_Z0)]
        f = U([box(x - 2.3, WALL + bh - 1.5, za, x + 1.5, SHELF[0] + 0.1, zb) for za, zb in ((VERT_Z0 - 1.6, VERT_Z0 + 5.0), (ze - 6.0, ze))])
        fins.append(f - box(x - 0.9, WALL + bh - 1.6, VERT_Z0, x + 0.9, WALL + bh + 0.4, D))
    return ridges, fins
def ridge_rects():
    rr = [(x - 2.4, VERT_Z0 - 1.7, x + 2.4, VERT_Z0 + VERT_L + 0.1) for k, x in VERT]
    rr += [(xc - 4.1, VERT_Z0 + VERT_L - 7.6, xc + 4.1, VERT_Z0 + VERT_L + 0.4) for xc in CLAMP_X]
    return rr

def win_cut(c, rr=1.0, n=6):   # okienko czujnika Ø7 z zaokrągleniem 1 mm od zewnątrz
    m = cyl('z', c, -1, WALL + 1, WIN_R, 48)
    f = lambda z: WIN_R + rr - math.sqrt(max(rr * rr - (rr - z) ** 2, 0.0))
    for i in range(n):
        z0, z1 = i / n * rr, (i + 1) / n * rr
        m = m + cyl('z', c, z0 - (0.01 if i == 0 else 0.0), z1, f(z0), 48, f(z1))
    return m

def shell():
    s = rbox(0, 0, 0, W, H, D + R, R)
    s = s - box(-1, -1, D - BACK, W + 1, H + 1, D + R + 1)          # skorupa kończy się na z 47, pokrywa 47–50 na całym obrysie
    s = s - rbox(WALL, WALL, WALL, W - WALL, H - WALL, D + R, max(R - WALL, 1.5))
    s = s - box(X0 + 2, CHIN + 2, -1, W - X0 - 2, CHIN + PW - 2, WALL + 0.01)
    sh = box(WALL, SHELF[0], LIP, W - WALL, SHELF[1], D - BACK - 0.4)
    for xb in XB: sh = sh - box(xb - BAR_HW - 0.6, SHELF[0] - 1, TAB_Z[0] - 0.4, xb + BAR_HW + 0.6, SHELF[1] + 1, D)
    sh = sh - cyl('y', (XL(60.0), 38.0), SHELF[0] - 1, SHELF[1] + 1, 6.0)
    s = s + sh
    s = s + (box(AX1 - 1.8, WALL, WALL, AX1, SHELF[0], D - BACK - 0.4) - cyl('x', (20.0, 38.0), AX1 - 3, AX1 + 1, 5.0))
    s = s + bar_blocks()
    for x in COVER_TOP: s = s + (cyl('z', (x, CT_YT), LIP, D - BACK, CT_R) + box(x - CT_R, CT_YT, LIP, x + CT_R, H - WALL + 0.5, D - BACK))
    for x in COVER_BOT: s = s + (cyl('z', (x, CT_YB), D - BACK - 14, D - BACK, CT_R) + box(x - CT_R, WALL - 0.5, D - BACK - 14, x + CT_R, CT_YB, D - BACK))
    for x in COVER_TOP: s = s - cyl('z', (x, CT_YT), D - BACK - 8, D - BACK + 0.1, 2.0)
    for x in COVER_BOT: s = s - cyl('z', (x, CT_YB), D - BACK - 8, D - BACK + 0.1, 2.0)
    s = s - bar_block_holes()
    # radar: cienka ścianka 1,2 mm + kieszeń z ogranicznikami i żeberkami zaciskowymi
    s = s - box(LD_C[0] - 14, LD_C[1] - 10, 1.2, LD_C[0] + 14, LD_C[1] + 10, WALL + 0.01)
    lw, lh = SIZES['ld']; bz0, bz1 = WALL + 5.3, WALL + 6.9; yb = LD_C[1] - lh / 2
    s = s + box(LD_C[0] - lw / 2, WALL - 0.1, 1.2, LD_C[0] + lw / 2, yb, bz1 + 6)
    for sgn in (-1, 1):
        e = LD_C[0] + sgn * (lw / 2 + 0.15)
        s = s + box(min(e, e + sgn * 2.2), WALL - 0.1, 1.2, max(e, e + sgn * 2.2), yb + lh + 1.5, bz1 + 6)
        s = s + box(min(e, e - sgn * 1.2), yb, 1.2, max(e, e - sgn * 1.2), yb + lh, bz0)
        s = s + cyl('z', (e - sgn * 0.05, yb + lh / 2), bz0, bz1 + 6, 0.35, 12)
    # okienka (Ø7, zaokrąglone) i logo = 6 otworów na wylot
    s = s - win_cut(APDS_C) - win_cut(TSL_C)
    s = s - dots_cut(LOGO_DOTS, 'z', -1, WALL + 1, 24)
    # komora: kropki w dnie (pełne, omijają rowki i słupek) i w prawym boku (z przodu) poza promieniem R8 i blokiem
    s = s - dots_cut(dot_grid(WALL + 4, AX1 - 4, 6.0, D - BACK - 6, 4.5, 1.5, avoid=ridge_rects()), 'y', -1, WALL + 1)
    side = dot_grid(R + 1.0, D - BACK - 4.0, R + 1.0, CHB_Y[0] - 1.5, 4.5, 1.5)          # u = z, v = y
    s = s - U([cyl('x', (v, u), -1, WALL + 1, r, 16) for u, v, r in side])
    rl, fn = vert_parts(); s = s + U(rl + fn)
    for xc in CLAMP_X:
        s = s + box(xc - 4.0, WALL - 0.1, VERT_Z0 + VERT_L - 7.5, xc + 4.0, WALL + 12.0, VERT_Z0 + VERT_L + 0.3)
        s = s - cyl('z', (xc, WALL + 7.0), VERT_Z0 + VERT_L - 6.0, VERT_Z0 + VERT_L + 0.4, 2.0)
    for k, c in (('apds', APDS_C), ('tsl', TSL_C)):
        for lx, ly in HOLES[k]:
            x, y = front_xy(k, c, lx, ly)
            s = s + cyl('z', (x, y), WALL - 0.1, WALL + 5.3, 2.4) - cyl('z', (x, y), WALL + 0.6, WALL + 5.4, 1.05)
    for k, x0, z0 in FLAT:
        w, d = SIZES[k]
        for lx, ly in HOLES[k]:
            x, z = flat_xz(x0, z0, d, lx, ly)
            s = s + cyl('y', (x, z), WALL - 0.1, WALL + FLAT_H0, 2.4) - cyl('y', (x, z), WALL + 0.6, WALL + FLAT_H0 + 0.1, 1.05)
        if k == 'ina':
            for lx, ly in INA_REST:
                x, z = flat_xz(x0, z0, d, lx, ly); s = s + cyl('y', (x, z), WALL - 0.1, WALL + FLAT_H0, 1.6)
    for xt in TIE_X:                                  # uchwyty na opaski (pkt 33)
        if any(abs(xt - xf) < 10 for xf in FOOT_X) or any(abs(xt - xc) < 10 for xc in COVER_BOT) or any(abs(xt - xb) < BLK_HW + 4 for xb in XB): continue
        s = s + (box(xt - 3.0, WALL - 0.1, 34.0, xt + 3.0, WALL + 3.6, 42.0) - box(xt - 2.1, WALL - 0.2, 33.9, xt + 2.1, WALL + 1.7, 42.1))
    for xf in FOOT_X:
        for zf in (12.0, 36.0):
            s = s + cyl('y', (xf, zf), WALL - 0.1, WALL + 1.6, 4.2) - cyl('y', (xf, zf), -1, WALL + 2, 1.7)
    for by in MP_BTN_Y:
        p = mp_T((0.0, MP_Y0 + by, MP_Z + 2.2)); s = s - cyl('x', (p[1], p[2]), W - WALL - 1, W + 1, 2.1)
    return s

def back_cover():
    c = rbox(0, 0, 0, W, H, D + R, R) - box(-1, -1, -1, W + 1, H + 1, D - BACK) - box(-1, -1, D, W + 1, H + 1, D + R + 1)
    c = c ^ box(-1, -1, -1, W + 1, H + 1, D + 1)
    ring = box(WALL + 0.4, WALL + 0.4, D - BACK - 2, W - WALL - 0.4, H - WALL - 0.4, D - BACK) - box(WALL + 2.4, WALL + 2.4, D - BACK - 3, W - WALL - 2.4, H - WALL - 2.4, D - BACK + 0.1)
    for x in COVER_TOP: ring = ring - cyl('z', (x, CT_YT), D - BACK - 3, D - BACK + 0.1, CT_R + 0.4)
    for x in COVER_BOT: ring = ring - cyl('z', (x, CT_YB), D - BACK - 3, D - BACK + 0.1, CT_R + 0.4)
    ring = ring - box(PWR_X - 5, -1, D - BACK - 3, PWR_X + 5, WALL + 3, D)
    c = c + ring
    for xe in (XB[0] + 34.0, XB[-1] - 34.0):          # uszy na ścianę (pkt 34), otwór „dziurka od klucza”
        ear = rbox(xe - 11, H - 14, D - BACK, xe + 11, H + 13, D, 1.4, 12)
        ear = ear - cyl('z', (xe, H + 6.0), D - BACK - 1, D + 1, 4.2) - box(xe - 2.1, H - 3.0, D - BACK - 1, xe + 2.1, H + 6.0, D + 1) - cyl('z', (xe, H - 3.0), D - BACK - 1, D + 1, 2.1)
        c = c + ear
    for i in range(NP):
        c = c - dots_cut(halftone(XB[i] + PW / 2, CHIN + PW * 0.61, 56.0), 'z', D - BACK - 3, D + 1, 14)
    for u0, u1 in ((max(AX1 - 86.0, SIDE + 2), AX1 - 4.0), (W - AX1 + 4.0, min(W - AX1 + 86.0, W - SIDE - 2))):
        c = c - dots_cut(dot_grid(u0, u1, WALL + 6, SHELF[0] - 6, 4.5, 1.5), 'z', D - BACK - 3, D + 1)
    for x in COVER_TOP: c = c - cyl('z', (x, CT_YT), D - BACK - 4, D + 1, 1.7)
    for x in COVER_BOT: c = c - cyl('z', (x, CT_YB), D - BACK - 4, D + 1, 1.7)
    c = c - (cyl('z', (PWR_X, 4.5), D - BACK - 4, D + 1, 4.0) + box(PWR_X - 4.0, -1, D - BACK - 4, PWR_X + 4.0, 4.5, D + 1))
    sx, sy = STICKER; scx, scy = XB[-1] - PW / 2, CHIN + 4 + sy / 2
    c = c - rbox(scx - sx / 2, scy - sy / 2, D - 0.4, scx + sx / 2, scy + sy / 2, D + 3, 2.0, 12)
    return c

def split(m):
    e = [-1.0] + list(SPLITS) + [W + 1]
    return [m ^ box(e[i], -1, -1, e[i + 1], H + 20, D + R + 1) for i in range(len(e) - 1)]
MOD_NAMES = ('prawy', 'srodkowy', 'lewy') if NP == 3 else ('prawy', 'lewy')       # wg rosnącego x (z przodu: prawy ma małe x)

def plexi(i): return box(XB[i] + 0.15, CHIN + 0.3, WALL + 0.05, XB[i + 1] - 0.15, CHIN + PW - 0.3, WALL + PLX)
def foam(i):  return box(XB[i] + 0.6, CHIN + 0.6, WALL + PLX, XB[i + 1] - 0.6, CHIN + PW - 0.6, PZ0) - box(XB[i] + 4.6, CHIN + 4.6, WALL, XB[i + 1] - 4.6, CHIN + PW - 4.6, PZ0 + 1)
def panel(i): return box(XB[i] + 0.2, CHIN + 0.2, PZ0, XB[i + 1] - 0.2, CHIN + PW - 0.2, PB)

def bar(k):
    xb = XB[k]; x0, x1 = max(WALL + 4.0, xb - BAR_HW), min(W - WALL - 4.0, xb + BAR_HW)
    b = box(x0, SHELF[1] + 0.3, BAR_Z[0], x1, CHIN + PW + 0.2, BAR_Z[1])
    b = b + box(x0, CHIN + PW - 8, TAB_Z[0], x1, H - WALL - 0.6, TAB_Z[1]) + box(x0, CHIN + PW - 8, BAR_Z[1] - 2, x1, CHIN + PW + 0.2, TAB_Z[0] + 0.5)
    b = b + box(x0, CHB_Y[0], TAB_Z[0], x1, SHELF[1] + 8, TAB_Z[1]) + box(x0, SHELF[1] + 0.3, BAR_Z[1] - 2, x1, SHELF[1] + 8, TAB_Z[0] + 0.5)
    for dx in (-7.0, 7.0):
        x = xb + dx
        if not (x0 + 2 < x < x1 - 2): continue
        for y in (TOPB_YC, CHB_YC): b = b - cyl('z', (x, y), TAB_Z[0] - 1, TAB_Z[1] + 1, 1.7)
    for i in (k - 1, k):
        if 0 <= i < NP:
            for sx, sy in PANEL_SCREWS:
                x = XB[i] + sx
                if x0 + 2 < x < x1 - 2: b = b - cyl('z', (x, CHIN + sy), BAR_Z[0] - 1, BAR_Z[1] + 1, 1.7) - cyl('z', (x, CHIN + sy), BAR_Z[1] - 3, BAR_Z[1] + 1, 3.0)
    if k == NP:
        for y in (MP_Y0 - 6.5, MP_Y0 + 45.5):
            p = mp_T((XB[0] + 4, y, 0)); b = b - cyl('z', (p[0], p[1]), BAR_Z[1] - 6, BAR_Z[1] + 0.1, 2.0)
    return b

def mp_bracket():
    mx, my, mz = MP_D, MP_Y0, MP_Z
    p = box(mx - 0.5, my - 2.0, mz - 5.0, mx + 65.0, my + 46.5, mz - 2.0)
    p = p - box(mx + 44, my + 8, mz - 6, mx + 66, my + 38, mz)
    p = p + box(mx + 4, my + 18, mz - 5.0, mx + 44, my + 24, mz - 0.5)
    for hx, hy in MP_HOLES: p = p + cyl('z', (mx + hx, my + hy), mz - 5.0, mz, 2.4) - cyl('z', (mx + hx, my + hy), mz - 5.1, mz + 0.1, 1.1)
    xb = XB[0]
    for y0 in (my - 9.5, my + 42.5):
        t = box(xb + 0.5, y0, TAB_Z[0], mx + 8, y0 + 6.0, TAB_Z[0] + 2.0) + box(mx - 0.5, y0, mz - 5.0, mx + 8, y0 + 6.0, TAB_Z[0] + 2.0)
        p = p + t - cyl('z', (xb + 4, y0 + 3.0), TAB_Z[0] - 1, TAB_Z[0] + 3, 1.7)
    zc = mz + 2.2                                      # grzebień prowadzący popychacze (pkt 15), rowki otwarte do przodu
    comb = box(WALL + 1.5, my + MP_BTN_Y[0] - 4.0, zc - 1.0, mx - 3.0, my + MP_BTN_Y[-1] + 3.0, zc + 4.0)
    comb = comb + box(xb + 0.5, my + MP_BTN_Y[-1] + 2.5, TAB_Z[0] + 0.05, mx - 3.0, my + 48.5, zc + 4.0)          # łącznik grzebienia z górnym zaczepem
    for by in MP_BTN_Y:
        comb = comb - cyl('x', (my + by, zc), WALL, mx, 1.7, 24) - box(WALL, my + by - 1.3, zc - 2.0, mx, my + by + 1.3, zc)
    return mp_Tm(p + comb)

def button_pins():
    mx, my, mz = MP_D, MP_Y0, MP_Z
    return [mp_Tm(cyl('x', (my + by, mz + 2.2), -0.6, WALL + 0.6, 1.9) + cyl('x', (my + by, mz + 2.2), WALL + 0.6, WALL + 1.2, 3.0)
                  + cyl('x', (my + by, mz + 2.2), WALL + 1.2, mx - 1.4, 1.5)) for by in MP_BTN_Y]

def clamp():
    xs = [x for k, x in VERT]; x0, x1 = min(xs) - 3.5, max(xs) + 3.5; z0 = VERT_Z0 + VERT_L + 0.4
    c = box(x0, WALL + 2.8, z0, x1, WALL + 12.0, z0 + 3.0)
    for xc in CLAMP_X: c = c - cyl('z', (xc, WALL + 7.0), z0 - 1, z0 + 4, 1.7)
    return c

def foot(tilt=0.0, frame='housing'):
    """nóżka prosta (tilt = 0) albo pochylona do tyłu o tilt°; 2 gniazda Ø13 × 1,6 na podkładki gumowe od spodu.
    frame='table' – do druku (spód płaski na stole), 'housing' – w układzie obudowy (do złożenia)."""
    hs = rbox(-40, 0, 0, 40, H, D + R, R) - box(-40, -1, D, 40, H + 1, D + R + 1)
    holes = U([cyl('y', (0, zf), -7.0, 0.1, 2.0) for zf in (12.0, 36.0)])
    rot = (lambda m: m.rotate([tilt, 0, 0])) if tilt else (lambda m: m)
    blk = rot(rbox(-11, -16, -4, 11, 12, D + 6, 4.0)); b = blk.bounding_box()
    if tilt: blk = m3d.Manifold.batch_hull([blk, rbox(-11, b[1], b[2] + 2, 11, b[1] + 4.0, b[5] - 2, 2.0)])
    f = blk - rot(hs) - rot(holes)
    bb = f.bounding_box(); y0 = bb[1]
    for zp in (bb[2] + 10.0, bb[5] - 10.0): f = f - cyl('y', (0, zp), y0 - 1, y0 + 1.6, 6.5, 32)
    return f.rotate([-tilt, 0, 0]) if (tilt and frame == 'housing') else f
def dowel(): return cyl('x', (0, 0), -4.8, 4.8, 1.45)

if __name__ == '__main__':
    import trimesh, sys
    out = sys.argv[1] if len(sys.argv) > 1 else f'v3.1_{NP}p'
    os.makedirs(out, exist_ok=True)
    def save(n, m):
        g = m.to_mesh(); tm = trimesh.Trimesh(np.asarray(g.vert_properties)[:, :3], np.asarray(g.tri_verts)); tm.export(f'{out}/{n}.stl')
        print(n, np.round(tm.bounds[1] - tm.bounds[0], 1), tm.is_watertight, len(tm.faces))
    S = split(shell()); C = split(back_cover())
    for i, n in enumerate(MOD_NAMES): save(f'modul_{n}', S[i]); save(f'pokrywa_{n}', C[i])
    for k in range(NP + 1): save(f'slupek_{k+1}', bar(k))
    for i in range(NP): save(f'plexi_{i+1}', plexi(i))
    save('wspornik_matrix_portal', mp_bracket()); save('nozka_prosta', foot()); save('nozka_pochylona_6st', foot(6.0, 'table')); save('kolek_3mm', dowel())
    save('listewka_blokujaca_czujniki', clamp())
    for i, p in enumerate(button_pins()): save(f'popychacz_{i+1}', p)
    print('W x H x D', W, H, D)
