"""DeskDots Ryflowany v1.1 – osobna wersja obudowy (2 albo 3 panele), zbudowana na sprawdzonym wnętrzu obudowy v3.5.
Różnice względem v3.5:
- front to JEDNA przyciemniana płyta plexi 3 mm na cały przód, klejona taśmą VHB 0,5 mm do płaskiego czoła modułów
  i podparta od dołu podstawą; panele LED wchodzą od tyłu w pełne okno i kończą się 1 mm za plexi;
- boki i góra ryflowane (podziałka 5 mm, wysokość 1,6 mm); łączenia modułów wypadają w rowkach, przyciski na osi wypukłości;
- wentylacja boczna: szczeliny schowane w rowkach (komora czujników po prawej, elektronika po lewej); bez otworów w czole;
- gładkie pole z oznaczeniami wokół przycisków; główki nie wystają ponad ryfle bardziej niż 0,6 mm;
- niska cofnięta podstawa zamiast nóżek: odcinki 160 mm łączą moduły od spodu i podpierają plexi;
- o 6 mm więcej miejsca za Matrix Portalem (panele bliżej przodu).
Układ współrzędnych: x rośnie w prawo PATRZĄC OD TYŁU (z przodu w lewo), y w górę, z w głąb (czoło modułów z = 0, plexi z = -3,5…-0,5, tył z = 50).
Liczba paneli: DD_NP (2 albo 3)."""
import math, os, numpy as np
import csg as m3d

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
TAPE = 0.5                        # taśma VHB między plexi a czołem modułów
PZ0 = 0.5                         # czoło paneli: 1 mm za plexi (0,5 taśma + 0,5 luz)
NAME, VER = 'DeskDots_Ryflowany', 'v1.1'
RIB_P, RIB_H, RIB_V = 5.0, 1.6, 0.2   # ryfle: podziałka, wysokość wypukłości i dna rowka ponad obrysem
GL = 0.3                          # plexi większa od obrysu o 0,3 mm (ryfle wystają 1,3 mm poza szkło)
PT = 15.0                         # grubość panelu: zmierzone 14,5–15 (pkt 65)
PB = PZ0 + PT
BACK = 3.0
X0 = SIDE
XB = [X0 + k * PW for k in range(NP + 1)]
SPLITS = tuple(XB[1:-1])
BAR_HW, BAR_Z = 14.5, (PB, PB + 10.0)
TAB_Z = (BAR_Z[1], BAR_Z[1] + 4.0)
BLK_HW = 15.0
TOPB_Y = (CHIN + PW + 0.5, H - WALL + 0.5)
CHB_Y = (29.5, CHIN - 2.0 + 0.3)                    # blok w listwie tuż pod półką – boki listwy wolne (pkt 26)
TOPB_YC, CHB_YC = (TOPB_Y[0] + H - WALL) / 2, 33.0
SHELF = (CHIN - 2.0, CHIN)
FIT = 0.3                         # luz pasowań – jeden parametr dla plexi, kołków, rowków płytek, popychaczy, pokrywy (pkt 56)
PANEL_SCREWS = [(10.0, 32.5), (150.0, 32.5), (10.0, 127.5), (150.0, 127.5)]   # zmierzone: rozstaw 140 × 95 (pkt 66)

def box(x0, y0, z0, x1, y1, z1): return m3d.Manifold.cube([x1 - x0, y1 - y0, z1 - z0]).translate([x0, y0, z0])
def cyl(ax, c, a0, a1, r, n=40, r1=None):
    r1 = r if r1 is None else r1
    m = m3d.Manifold.cylinder(a1 - a0, r, r1, n)
    if ax == 'z': return m.translate([c[0], c[1], a0])
    if ax == 'x': return m.rotate([0, 90, 0]).translate([a0, c[0], c[1]])
    if ax == 'y': return m.rotate([-90, 0, 0]).translate([c[0], a0, c[1]])
def rbox(x0, y0, z0, x1, y1, z1, r, n=24): return m3d.Manifold.rbox([x1 - x0, y1 - y0, z1 - z0], r, n).translate([x0, y0, z0])
def rrect(x0, y0, x1, y1, r):     # obrys prostokąta z łukami (przeciwnie do zegara)
    q = r * (1 - math.sqrt(0.5))
    return [('l', (x0 + r, y0), (x1 - r, y0)), ('a', (x1 - r, y0), (x1 - q, y0 + q), (x1, y0 + r)), ('l', (x1, y0 + r), (x1, y1 - r)), ('a', (x1, y1 - r), (x1 - q, y1 - q), (x1 - r, y1)),
            ('l', (x1 - r, y1), (x0 + r, y1)), ('a', (x0 + r, y1), (x0 + q, y1 - q), (x0, y1 - r)), ('l', (x0, y1 - r), (x0, y0 + r)), ('a', (x0, y0 + r), (x0 + q, y0 + q), (x0 + r, y0))]
def rprism(x0, y0, x1, y1, r, z0, z1): return m3d.Manifold.prism(rrect(x0, y0, x1, y1, r), z0, z1)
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
FOOT_X = (100.0, 244.0) if NP == 2 else (100.0, 244.0, 260.0, 404.0)      # wkręty podstawy
BASE_X = [92.0 + 160.0 * i for i in range(NP - 1)]                      # odcinki podstawy 160 mm: każdy spina dwa moduły
SIZES = {'apds': (25.4, 17.78), 'tsl': (25.4, 17.78), 'ld': (22.0, 16.0), 'bme': (25.4, 17.78), 'sht': (25.4, 17.78), 'scd': (25.4, 22.86), 'hub': (25.4, 17.78), 'ina': (25.4, 20.32)}
H4 = [(2.54, 2.54), (2.54, 15.24), (22.86, 2.54), (22.86, 15.24)]
HOLES = {'apds': H4, 'hub': H4, 'tsl': H4, 'ina': [(2.54, 17.78), (22.86, 17.78)]}
INA_REST = [(7.5, 5.5), (17.9, 5.5)]           # INA228 (pkt 63), zaciski do tyłu
FLAT_H0 = 4.0
FLAT = [('hub', XL(128.0 + 25.4), 14.0), ('ina', XL(24.0 + 25.4), 5.0)]
# czujniki powietrza pionowo; elementy w stronę +x (do przegrody); płytka z 8,0–33,4
VERT = [('scd', AX1 - 18.0), ('bme', AX1 - 38.0), ('sht', AX1 - 60.0)]
VERT_Z0, VERT_L = 8.0, 25.4
CLAMP_Z = (VERT_Z0 + VERT_L + 0.4, VERT_Z0 + VERT_L + 6.4)   # listewka blokująca na dnie za płytkami (pkt 39)
CLAMP_H = 5.0                                 # niżej niż gniazda QT (pkt 68)
SHELF2 = (32.6, 33.8)                         # dolna płyta podwójnej półki nad komorą (pkt 40): szczelina powietrza 33,8–36,8
KEY_X = (XB[0] + 18.0, XB[-1] - 18.0)         # dziurki na wkręt w górnych rogach pokrywy (pkt 38)
KEY_Y = H - 26.0
MPB_A, MPB_B = 49.5, 4.5                      # zaczepy wspornika MP (od dołu płytki, układ „przy x = 0”): A na słupku, B we wnęce słupka pod wtyczką USB (pkt 70)
NOTCH_Y, NOTCH_Z = (94.0, 136.0), PB + 5.5    # wnęka w lewym słupku na kątową wtyczkę USB-C (pkt 72)
COMB_SCREWS = (23.5, 33.5)                    # wkręty grzebienia do słupka (między rzędami popychaczy, pkt 44)
# Matrix Portal S3 – układ liczony „przy x = 0” (jak w v3) i obracany o 180° wokół z na lewą stronę (z przodu)
MP_W, MP_H = 64.6, 44.5
MP_D = BAR_HW + XB[0] + 1.5                   # odległość lewej krawędzi płytki od ściany (28)
MP_Y0, MP_Z = CHIN + 25.0, PB + 10.0          # dół płytki, spód płytki
MP_BTN_Y = (18.5, 28.5, 38.5)                 # od strony USB: DOWN, UP, RESET (pkt 54)
MP_BTN = ('down', 'up', 'reset')
PIN_R = 1.9
MP_HOLES = [(7.62, 15.88), (48.26, 15.88), (7.62, 35.56), (48.26, 35.56)]
def mp_T(p):  return (W - p[0], 2 * MP_Y0 + MP_H - p[1], p[2])
def mp_Tm(m): return m.rotate([0, 0, 180]).translate([W, 2 * MP_Y0 + MP_H, 0])
PWR_X = XL(40.0)                              # wycięcie na przewód zasilania w dolnej krawędzi pokrywy (pkt 17)
COVER_TOP = [x for i in range(NP) for x in (XB[i] + 40.0, XB[i] + 120.0)]
COVER_BOT = [x for x in COVER_TOP if x > AX1 + 6]
CT_R, CT_YT, CT_YB = 3.8, H - WALL - 3.0, WALL + 3.0
LOGO_DOTS = [(22.0 + (i - 1) * 4.2, 15.0 + (0.5 - j) * 4.2, 1.3) for j in range(2) for i in range(3)]   # grawer na plexi (prawy dół z przodu)
# mostki na opaski: liczone od końców (moduły skrajne identyczne w 2p i 3p), poza obrysem huba i INA260 (pkt 60)
TIE_X = [AX1 + 30.0] + ([W / 2 + 30.0] if NP == 3 else []) + [XL(163.0), XL(76.0)]
STICKER = (64.0, 32.0)                        # naklejka (szer. × wys.) – wgłębienie 0,4 mm na pokrywie nad panelem lewym (z przodu)

def front_xy(k, c, lx, ly): w, h = SIZES[k]; return (c[0] + w / 2 - lx, c[1] - h / 2 + ly)
def flat_xz(x, z, d, lx, ly, k=None): return (x + SIZES[k][0] - lx, z + ly) if k == 'ina' else (x + lx, z + d - ly)     # INA228 zaciskami do tyłu

END_BLK_Y = (SHELF[1] - 0.1, SHELF[1] + 12.0)            # blok skrajnego słupka nad półką, przy boku (poza drogą plexi)
def end_blk_x(k): return (WALL - 0.1, X0 - 0.3) if k == 0 else (W - X0 + 0.3, W - WALL + 0.1)
def bar_blocks():
    out = []
    for k, xb in enumerate(XB):
        x0, x1 = max(WALL - 0.1, xb - BLK_HW), min(W - WALL + 0.1, xb + BLK_HW)
        out.append(box(x0, TOPB_Y[0], BAR_Z[0], x1, TOPB_Y[1], BAR_Z[1]))
        if k in (0, NP):
            a, b = end_blk_x(k); out.append(box(a, END_BLK_Y[0], BAR_Z[0], b, END_BLK_Y[1], BAR_Z[1] - 0.6))
        else:
            out.append(box(x0, CHB_Y[0], BAR_Z[0], x1, CHB_Y[1], BAR_Z[1]))
    return U(out)
def end_hole(k): a, b = end_blk_x(k); return ((a + b) / 2, (END_BLK_Y[0] + END_BLK_Y[1]) / 2)
def bar_block_holes():
    out = []
    for k, xb in enumerate(XB):
        for dx in (-7.0, 7.0):
            x = xb + dx
            if not (WALL + 2.5 < x < W - WALL - 2.5): continue
            for y in ((TOPB_YC,) if k in (0, NP) else (TOPB_YC, CHB_YC)): out.append(cyl('z', (x, y), BAR_Z[1] - 6.0, BAR_Z[1] + 0.1, 2.0))
        if k in (0, NP): out.append(cyl('z', end_hole(k), BAR_Z[1] - 6.6, BAR_Z[1] + 0.1, 2.0))
        if xb in SPLITS:
            for y in (TOPB_YC, CHB_YC): out.append(cyl('x', (y, BAR_Z[0] + 2.5), xb - 5.2, xb + 5.2, 1.6))
    return U(out)

def vert_parts():
    ridges, fins = [], []
    for k, x in VERT:
        bw, bh = SIZES[k]; ze = VERT_Z0 + VERT_L
        g = 0.8 + FIT / 3
        ridges += [box(x - g - 1.4, WALL - 0.1, VERT_Z0, x - g, WALL + 2.5, ze),
                   box(x + g, WALL - 0.1, VERT_Z0, x + g + 1.4, WALL + 2.5, ze),
                   box(x - 2.3, WALL - 0.1, VERT_Z0 - 1.6, x + 2.3, WALL + 2.5, VERT_Z0)]
        f = U([box(x - 2.3, WALL + bh - 1.5, za, x + 1.5, SHELF2[0] + 0.1, zb) for za, zb in ((VERT_Z0 - 1.6, VERT_Z0 + 5.0), (ze - 6.0, ze))])
        fins.append(f - box(x - 0.9, WALL + bh - 1.6, VERT_Z0, x + 0.9, WALL + bh + 0.4, D))
    return ridges, fins
def ridge_rects():
    rr = [(x - 2.4, VERT_Z0 - 1.7, x + 2.4, VERT_Z0 + VERT_L + 0.1) for k, x in VERT]
    xs = [x for k, x in VERT]; rr.append((min(xs) - 3.6, CLAMP_Z[0] - 0.1, max(xs) + 3.6, CLAMP_Z[1] + 0.1))
    return rr
def chamber_floor_dots():
    """kropki w dnie komory – osobna, wyśrodkowana siatka w każdej sekcji między rowkami płytek (pkt 45);
    rzędy (z) wspólne dla wszystkich sekcji, pełne kropki poza rowkami, listewką i nóżką"""
    xs = sorted(x for k, x in VERT)
    xa = [R + 0.6] + [x + 2.4 for x in xs]; xb_ = [x - 2.4 for x in xs] + [min(AX1 - 1.8, FOOT_X[0] - 11.0) - 1.5]
    out = []
    for a, b in zip(xa, xb_):
        out += dot_grid(a, b, R + 0.5, D - BACK - 3.2, 4.5, 1.5, avoid=ridge_rects())
    return out
def clamp_screws():
    xs = [x for k, x in VERT]; return [(min(xs) - 3.5 + 4.0, (CLAMP_Z[0] + CLAMP_Z[1]) / 2), (max(xs) + 3.5 - 4.0, (CLAMP_Z[0] + CLAMP_Z[1]) / 2)]

def win_cut(c, rr=1.0, n=6):   # okienko czujnika Ø7 z zaokrągleniem 1 mm od zewnątrz
    m = cyl('z', c, -1, WALL + 1, WIN_R, 48)
    f = lambda z: WIN_R + rr - math.sqrt(max(rr * rr - (rr - z) ** 2, 0.0))
    for i in range(n):
        z0, z1 = i / n * rr, (i + 1) / n * rr
        m = m + cyl('z', c, z0 - (0.01 if i == 0 else 0.0), z1, f(z0), 48, f(z1))
    return m

def ribbed_outline():
    """obrys z ryflami na bokach i górze; spód płaski. Rowki: góra co 5 mm od x = 12 (wypadają na łączeniach 172 / 332),
    boki od y = 11,5 (wypukłości na osiach przycisków y = 69, 79, 89)"""
    def pt(x, y, nx, ny, d): return (x + nx * d, y + ny * d)
    arc_l = R * math.pi / 2; V = []                                        # punkty rowków: (x, y, nx, ny), od prawego dołu przeciwnie do zegara
    def right(s):                                                          # droga po prawej krawędzi i prawym górnym rogu, s = 0 w (W, 11,5)
        if s < 0:                                                          # dolny róg
            a = max(0.0, -s - (11.5 - R)) / R
            return (W, 11.5 + s, 1, 0) if -s <= 11.5 - R else (W - R + R * math.cos(a), R - R * math.sin(a), math.cos(a), -math.sin(a))
        L = H - R - 11.5
        if s <= L: return (W, 11.5 + s, 1, 0)
        if s <= L + arc_l: a = (s - L) / R; return (W - R + R * math.cos(a), H - R + R * math.sin(a), math.cos(a), math.sin(a))
        return (W - R - (s - L - arc_l), H, 0, 1)
    ys = [i * RIB_P for i in range(-2, 39)]; end = H - R - 11.5 + arc_l + 4.0; a0 = 190.0
    side = ys + [a0 + (end - a0) * i / 3 for i in (1, 2, 3)]
    top_n = int(round((W - 24.0) / RIB_P)); out = []; edge = []
    for i in range(len(side) - 1): edge.append((right(side[i]), right((side[i] + side[i + 1]) / 2), right(side[i + 1])))
    for i in range(top_n): x = W - 12.0 - i * RIB_P; edge.append(((x, H, 0, 1), (x - RIB_P / 2, H, 0, 1), (x - RIB_P, H, 0, 1)))
    mir = lambda q: (W - q[0], q[1], -q[2], q[3])
    for i in range(len(side) - 2, -1, -1): edge.append((mir(right(side[i + 1])), mir(right((side[i] + side[i + 1]) / 2)), mir(right(side[i]))))
    for A, M, B in edge: out.append(('a', pt(*A, RIB_V), pt(*M, RIB_H), pt(*B, RIB_V)))
    # zamknięcie spodem: od ostatniego rowka (lewy dół) do pierwszego (prawy dół)
    pL, pR = out[-1][3], out[0][1]; am = -math.pi / 4 - 0.40
    aR = (W - R + R * math.cos(am), R + R * math.sin(am)); aL = (W - aR[0], aR[1])
    out += [('a', pL, aL, (R, 0.0)), ('l', (R, 0.0), (W - R, 0.0)), ('a', (W - R, 0.0), aR, pR)]
    return out
def body(z0, z1): return m3d.Manifold.prism(ribbed_outline(), z0, z1)
SLOT_Y = (11.5, 16.5, 21.5, 26.5)              # szczeliny w dnach rowków
def side_slots():
    out = []
    for xa, xb in ((-3.0, WALL + 0.5), (W - WALL - 0.5, W + 3.0)):
        for y in SLOT_Y:
            for k in range(4): out.append(box(xa, y - 1.0, 5.5 + 10.0 * k, xb, y + 1.0, 13.5 + 10.0 * k))
    return U(out)
BTN_FIELD = (61.5, 96.5,   15.0, 34.0)         # gładkie pole przycisków: y0, y1, z0, z1
def button_field():
    y0, y1, z0, z1 = BTN_FIELD; r = 4.0
    return box(W, y0 + r, z0, W + 3, y1 - r, z1) + box(W, y0, z0 + r, W + 3, y1, z1 - r) + U([cyl('x', (y, z), W, W + 3, r, 32) for y in (y0 + r, y1 - r) for z in (z0 + r, z1 - r)])
CT_L = 14.0                                   # wszystkie tulejki pokrywy jednakowe (pkt 50)
def cover_tube(x, yc, yw):
    """tulejka pod wkręt pokrywy: walec + mostek do ściany (yw) + żebro 45° od przodu – druk bez podpór"""
    z0 = D - BACK - CT_L; sg = 1 if yw > yc else -1
    t = cyl('z', (x, yc), z0, D - BACK, CT_R) + box(x - CT_R, min(yc, yw + sg * 0.5), z0, x + CT_R, max(yc, yw + sg * 0.5), D - BACK)
    wall = box(x - CT_R, min(yw - sg * 0.2, yw + sg * 0.5), z0 - 8.0, x + CT_R, max(yw - sg * 0.2, yw + sg * 0.5), z0 - 7.8)
    g = m3d.Manifold.batch_hull([cyl('z', (x, yc), z0, z0 + 0.2, CT_R), box(x - CT_R, min(yc, yw), z0, x + CT_R, max(yc, yw), z0 + 0.2), wall])
    return t + (g ^ box(x - CT_R - 1, min(yw, yw - sg * 3.6), z0 - 9, x + CT_R + 1, max(yw, yw - sg * 3.6), z0 + 0.3))   # żebro tylko przy ścianie – nie wchodzi w płytki
# pianka uszczelniająca komorę od tyłu (pkt 52): pas na przegrodzie i na tylnej krawędzi dolnej półki, 1,4 mm (EPDM 2 mm ściśnięta)
CH_FOAM = [(AX1 - 1.8, WALL + 2.5, D - BACK - 1.4, AX1, SHELF2[0] + 0.1), (WALL + 2.5, SHELF2[0], D - BACK - 1.4, AX1, SHELF[0] + 0.8)]
def chamber_foam(): return U([box(c[0], c[1], c[2], c[3], c[4], D - BACK - 0.05) for c in CH_FOAM])
def shell():
    s = body(0.0, D - BACK) - button_field()                         # skorupa kończy się na z 47, pokrywa 47–50 na całym obrysie
    s = s - rbox(WALL, WALL, WALL, W - WALL, H - WALL, D + R, max(R - WALL, 1.5))
    s = s - box(X0 - 0.3, CHIN - 0.3, -1, W - X0 + 0.3, CHIN + PW + 0.3, WALL + 0.01)      # pełne okno na panele
    sh = box(WALL, SHELF[0], LIP, W - WALL, SHELF[1], D - BACK - 0.4)
    for xb in SPLITS: sh = sh - box(xb - BAR_HW - 0.6, SHELF[0] - 1, TAB_Z[0] - 0.4, xb + BAR_HW + 0.6, SHELF[1] + 1, D)
    # nad komorą: półka podwójna – górna 1,2 mm, szczelina 3 mm, dolna 1,2 mm, szczelina zamknięta z tyłu (pkt 40)
    sh = sh - box(WALL + 1.2, SHELF[0] - 0.1, LIP + 1.2, AX1, SHELF[1] - 1.2, D - BACK - 2.6)
    sh = sh + box(WALL, SHELF2[0], LIP, AX1, SHELF2[1], D - BACK - 0.4) + box(WALL, SHELF2[0], D - BACK - 2.6, AX1, SHELF[1], D - BACK - 0.4)
    sh = sh - box(XL(70.0), SHELF[0] - 1, 30.0, XL(50.0), SHELF[1] + 1, D)      # przepust otwarty od tyłu: przejdzie kątowa wtyczka USB-C (pkt 72)
    s = s + sh
    s = s + (box(AX1 - 1.8, WALL, WALL, AX1, SHELF[0], D - BACK - 0.4) - cyl('x', (20.0, 38.0), AX1 - 3, AX1 + 1, 5.0))
    s = s - U([box(c[0] - 0.01, c[1], c[2], c[3] + 0.01, c[4], D) for c in CH_FOAM])      # miejsce na piankę komory
    s = s + bar_blocks()
    for x in COVER_TOP: s = s + cover_tube(x, CT_YT, H - WALL)
    for x in COVER_BOT: s = s + cover_tube(x, CT_YB, WALL)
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
    # okienka czujników za plexi (Ø7)
    s = s - win_cut(APDS_C) - win_cut(TSL_C)
    # komora: kropki w dnie (pełne, omijają rowki i słupek) i w prawym boku (z przodu) poza promieniem R8 i blokiem
    s = s - dots_cut(chamber_floor_dots(), 'y', -1, WALL + 1)
    s = s - side_slots()
    rl, fn = vert_parts(); s = s + U(rl + fn)
    for xc, zc in clamp_screws():                       # wkręty M3 od spodu w listewkę (łeb w pogłębieniu)
        s = s - cyl('y', (xc, zc), -1, WALL + 1, 1.7) - cyl('y', (xc, zc), -1, 1.0, 3.1)
    for k, c in (('apds', APDS_C), ('tsl', TSL_C)):
        for lx, ly in HOLES[k]:
            x, y = front_xy(k, c, lx, ly)
            s = s + cyl('z', (x, y), WALL - 0.1, WALL + 5.3, 2.4) - cyl('z', (x, y), WALL + 0.6, WALL + 5.4, 1.05)
    for k, x0, z0 in FLAT:
        w, d = SIZES[k]
        for lx, ly in HOLES[k]:
            x, z = flat_xz(x0, z0, d, lx, ly, k)
            s = s + cyl('y', (x, z), WALL - 0.1, WALL + FLAT_H0, 2.4) - cyl('y', (x, z), WALL + 0.6, WALL + FLAT_H0 + 0.1, 1.05)
        if k == 'ina':
            for lx, ly in INA_REST:
                x, z = flat_xz(x0, z0, d, lx, ly, k); s = s + cyl('y', (x, z), WALL - 0.1, WALL + FLAT_H0, 1.6)
    for xt in TIE_X:                                  # uchwyty na opaski (pkt 33)
        s = s + (box(xt - 3.0, WALL - 0.1, 27.0, xt + 3.0, WALL + 3.6, 35.0) - box(xt - 2.1, WALL - 0.2, 26.9, xt + 2.1, WALL + 1.7, 35.1))
    # odciążenie przewodu zasilania (pkt 51): mostek na opaskę tuż za wejściem, kabel przypięty do dna
    s = s + (box(PWR_X + 5.0, WALL - 0.1, 36.0, PWR_X + 11.0, WALL + 4.5, 43.0) - box(PWR_X + 4.9, WALL - 0.2, 38.0, PWR_X + 11.1, WALL + 2.2, 41.0))
    for xf in FOOT_X:
        for zf in (12.0, 36.0):
            s = s + cyl('y', (xf, zf), WALL - 0.1, WALL + 1.6, 4.2) - cyl('y', (xf, zf), -1, WALL + 2, 1.7)
    for by in MP_BTN_Y:
        p = mp_T((0.0, MP_Y0 + by, MP_Z + 2.2)); s = s - cyl('x', (p[1], p[2]), W - WALL - 1, W + 1, PIN_R + FIT * 0.7)
    s = s - button_marks()
    return s

def back_cover():
    c = body(D - BACK, D)
    ring = box(WALL + 0.4, WALL + 0.4, D - BACK - 2, W - WALL - 0.4, H - WALL - 0.4, D - BACK) - box(WALL + 2.4, WALL + 2.4, D - BACK - 3, W - WALL - 2.4, H - WALL - 2.4, D - BACK + 0.1)
    for x in COVER_TOP: ring = ring - cyl('z', (x, CT_YT), D - BACK - 3, D - BACK + 0.1, CT_R + FIT + 0.1)
    for x in COVER_BOT: ring = ring - cyl('z', (x, CT_YB), D - BACK - 3, D - BACK + 0.1, CT_R + FIT + 0.1)
    ring = ring - box(PWR_X - 5, -1, D - BACK - 3, PWR_X + 5, WALL + 3, D)
    c = c + ring
    for xe in KEY_X:                                   # dziurka od klucza w pokrywie + kieszeń od środka (pkt 38)
        pocket = box(xe - 7.0, KEY_Y - 7.5, D - BACK - 5.0, xe + 7.0, KEY_Y + 14.5, D - BACK + 0.1) - box(xe - 5.6, KEY_Y - 6.1, D - BACK - 3.8, xe + 5.6, KEY_Y + 13.1, D - BACK + 0.2)
        c = c + pocket
    for i in range(NP):
        c = c - dots_cut(halftone(XB[i] + PW / 2, CHIN + PW * 0.61, 56.0), 'z', D - BACK - 3, D + 1, 14)
    for u0, u1 in ((max(AX1 - 86.0, SIDE + 2), AX1 - 4.0), (W - AX1 + 4.0, min(W - AX1 + 86.0, W - SIDE - 2))):
        c = c - dots_cut(dot_grid(u0, u1, WALL + 6, SHELF[0] - 6, 4.5, 1.5), 'z', D - BACK - 3, D + 1)
    for x in COVER_TOP: c = c - cyl('z', (x, CT_YT), D - BACK - 4, D + 1, 1.7)
    for x in COVER_BOT: c = c - cyl('z', (x, CT_YB), D - BACK - 4, D + 1, 1.7)
    for xe in KEY_X: c = c - cyl('z', (xe, KEY_Y), D - BACK - 0.5, D + 1, 4.6) - box(xe - 2.2, KEY_Y, D - BACK - 0.5, xe + 2.2, KEY_Y + 9.0, D + 1) - cyl('z', (xe, KEY_Y + 9.0), D - BACK - 0.5, D + 1, 2.2)
    c = c - (cyl('z', (PWR_X, 4.5), D - BACK - 4, D + 1, 4.0) + box(PWR_X - 4.0, -1, D - BACK - 4, PWR_X + 4.0, 4.5, D + 1))
    sx, sy = STICKER; scx, scy = XB[-1] - PW / 2, CHIN + 4 + sy / 2
    c = c - rprism(scx - sx / 2, scy - sy / 2, scx + sx / 2, scy + sy / 2, 2.0, D - 0.4, D + 1)
    return c

def split(m):
    e = [-5.0] + list(SPLITS) + [W + 5]
    return [m ^ box(e[i], -1, -1, e[i + 1], H + 20, D + R + 1) for i in range(len(e) - 1)]
MOD_NAMES = ('prawy', 'srodkowy', 'lewy') if NP == 3 else ('prawy', 'lewy')       # wg rosnącego x (z przodu: prawy ma małe x)

def plexi():
    """jedna płyta na cały front; dolna krawędź (y = 0) stoi na podstawie"""
    return rprism(-GL, 0.0, W + GL, H + GL, R + GL, -TAPE - PLX, -TAPE)
TAPES = [(4.0, H - 10.0, W - 4.0, H - 2.0), (2.0, 46.0, 10.0, H - 12.0), (W - 10.0, 46.0, W - 2.0, H - 12.0), (4.0, 28.5, W - 4.0, 36.5), (10.0, 1.5, W - 10.0, 9.5)]
def tape(): return U([box(x0, y0, -TAPE, x1, y1, 0.0) for x0, y0, x1, y1 in TAPES])      # VHB 8 mm: rama + dolny pas (odcina światło paneli od okienek czujników)
def panel(i): return box(XB[i] + 0.2, CHIN + 0.2, PZ0, XB[i + 1] - 0.2, CHIN + PW - 0.2, PB)

def bar(k):
    xb = XB[k]; x0, x1 = max(WALL + 4.0, xb - BAR_HW), min(W - WALL - 4.0, xb + BAR_HW)
    b = box(x0, (END_BLK_Y[1] + 0.3) if k in (0, NP) else (SHELF[1] + 0.3), BAR_Z[0], x1, CHIN + PW + 0.2, BAR_Z[1])
    b = b + box(x0, CHIN + PW - 8, TAB_Z[0], x1, H - WALL - 0.6, TAB_Z[1]) + box(x0, CHIN + PW - 8, BAR_Z[1] - 2, x1, CHIN + PW + 0.2, TAB_Z[0] + 0.5)
    if k in (0, NP):                             # zaczep dolny skrajnego słupka – na blok nad półką przy boku (nie przez komorę, pkt 40)
        a, c_ = end_blk_x(k); ta, tb = (WALL + 0.5, x1) if k == 0 else (x0, W - WALL - 0.5)
        b = b + box(ta, SHELF[1] + 0.3, BAR_Z[1] - 0.6, tb, END_BLK_Y[1] + 1.0, TAB_Z[1] - 0.6)
        b = b - cyl('z', end_hole(k), BAR_Z[1] - 1.0, TAB_Z[1] + 1, 1.7)
    else:
        b = b + box(x0, CHB_Y[0], TAB_Z[0], x1, SHELF[1] + 8, TAB_Z[1]) + box(x0, SHELF[1] + 0.3, BAR_Z[1] - 2, x1, SHELF[1] + 8, TAB_Z[0] + 0.5)
    for dx in (-7.0, 7.0):
        x = xb + dx
        if not (x0 + 2 < x < x1 - 2): continue
        for y in ((TOPB_YC,) if k in (0, NP) else (TOPB_YC, CHB_YC)): b = b - cyl('z', (x, y), TAB_Z[0] - 1, TAB_Z[1] + 1, 1.7)
    for i in (k - 1, k):
        if 0 <= i < NP:
            for sx, sy in PANEL_SCREWS:
                x = XB[i] + sx
                if x0 + 2 < x < x1 - 2: b = b - cyl('z', (x, CHIN + sy), BAR_Z[0] - 1, BAR_Z[1] + 1, 1.7) - cyl('z', (x, CHIN + sy), BAR_Z[1] - 3, BAR_Z[1] + 1, 3.0)
    if k == NP:
        b = b - box(x0 - 1, NOTCH_Y[0], NOTCH_Z, x1 + 1, NOTCH_Y[1], TAB_Z[1] + 1)
        for c in MP_BTN_Y:                       # rowki pod kołnierze popychaczy, żeby dało się je wsunąć przy zamontowanym słupku
            y = mp_T((0.0, MP_Y0 + c, 0))[1]; b = b - box(x0 - 1, y - 3.2, BAR_Z[1] - 1.1, x1 + 1, y + 3.2, BAR_Z[1] + 0.1)
        for dx, y in [(4.0, MPB_A + 3.0)] + [(3.0, c) for c in COMB_SCREWS]:
            p = mp_T((XB[0] + dx, MP_Y0 + y, 0)); b = b - cyl('z', (p[0], p[1]), BAR_Z[1] - 6, BAR_Z[1] + 0.1, 2.0)
        p = mp_T((XB[0] + 4.0, MP_Y0 + MPB_B + 3.0, 0)); b = b - cyl('z', (p[0], p[1]), BAR_Z[0] - 1, NOTCH_Z + 0.1, 2.0)
    return b

def mp_bracket():
    """wspornik MP (układ „przy x = 0”, potem obrót 180° wokół z): pełna płyta pod tulejkami, okno tylko pod złącze (pkt 42),
    zaczepy na lewy słupek poza rzędami śrub paneli (pkt 43)"""
    mx, my, mz = MP_D, MP_Y0, MP_Z
    p = box(mx - 0.5, my - 2.0, mz - 5.0, mx + 65.0, my + 46.5, mz - 2.0)
    p = p - box(mx + 53.0, my + 8.0, mz - 6, mx + 61.5, my + 36.5, mz)
    p = p + box(mx + 4, my + 15.5, mz - 5.0, mx + 43.7, my + 24.5, mz - 0.5) + box(mx + 43.7, my + 2, mz - 5.0, mx + 52, my + 42, mz - 0.5)
    for hx, hy in MP_HOLES: p = p + cyl('z', (mx + hx, my + hy), mz - 5.0, mz, 2.4) - cyl('z', (mx + hx, my + hy), mz - 5.1, mz + 0.1, 1.1)
    xb = XB[0]; ya, yb = my + MPB_A, my + MPB_B
    p = p + box(xb + 0.5, ya, TAB_Z[0], mx + 7.8, ya + 6.0, TAB_Z[0] + 2.0) + box(mx - 0.5, my + 45.2, mz - 5.0, mx + 7.8, ya + 6.0, TAB_Z[0] + 2.0) - cyl('z', (xb + 4, ya + 3.0), TAB_Z[0] - 1, TAB_Z[0] + 3, 1.7)
    p = p + box(xb + 0.5, yb, NOTCH_Z + 0.1, mx + 1.0, yb + 6.0, mz - 2.0) - cyl('z', (xb + 4, yb + 3.0), NOTCH_Z - 1, mz, 1.7) - cyl('z', (xb + 4, yb + 3.0), mz - 3.6, mz - 1.9, 1.7, 40, 3.4)   # M3 × 6 z łbem stożkowym
    p = p - box(mx + 8.5, my - 3.0, mz - 6.0, mx + 43.5, my + 6.0, mz + 1.0)                                                  # wycięcie nad gniazdem J1 panelu i pod lutami listwy goldpin
    # kropki tylko w cienkiej płycie (pkt 49, 59, 62); omijają zgrubienia, tulejki, okno i krawędzie
    av = [(mx + 52.5, my + 7.5, mx + 62.0, my + 37.0), (mx + 62.5, my - 5, mx + 80, my + 50)]
    av += [(mx + 4, my + 15.5, mx + 43.7, my + 24.5), (mx + 43.7, my + 2, mx + 52, my + 42), (mx - 1, my - 60, mx + 7.2, my + 60), (mx + 8.0, my - 5.0, mx + 44.0, my + 6.5)]   # zgrubienia i pas przy zaczepach – pełny materiał (pkt 62)
    av += [(mx + hx - 2.4, my + hy - 2.4, mx + hx + 2.4, my + hy + 2.4) for hx, hy in MP_HOLES]
    p = p - dots_cut(dot_grid(mx + 3.3, mx + 69.7, my - 1.0, my + 45.5, 4.5, 1.5, avoid=av), 'z', mz - 6, mz + 1)
    for hx, hy in MP_HOLES: p = p - cyl('z', (mx + hx, my + hy), mz - 6.0, mz + 1.0, 1.1)     # na końcu: pas przy zaczepach nie zalewa otworów
    return mp_Tm(p)

def comb():
    """grzebień popychaczy – osobna część przykręcana 2 wkrętami do lewego słupka (pkt 44); rowki otwarte do przodu"""
    mx, my, mz = MP_D, MP_Y0, MP_Z; zc = mz + 2.2
    y0, y1 = my + MP_BTN_Y[0] - 4.0, my + MP_BTN_Y[-1] + 4.0
    c = box(WALL + 1.5, y0, zc - 1.0, mx - 3.0, y1, zc + 4.0) + box(XB[0] - 3.0, y0, TAB_Z[0] + 0.05, mx - 3.0, y1, zc - 0.9)
    for by in MP_BTN_Y:
        c = c - cyl('x', (my + by, zc), WALL, mx, 1.7, 24) - box(WALL, my + by - 1.3, zc - 2.4, mx, my + by + 1.3, zc)
    for cy in COMB_SCREWS:
        c = c - cyl('z', (XB[0] + 3.0, my + cy), TAB_Z[0] - 1, zc + 5, 1.7) - cyl('z', (XB[0] + 3.0, my + cy), zc + 1.2, zc + 5, 3.0)
    return mp_Tm(c)

def button_pins():
    """popychacze: UP/DOWN wystają 2 mm z zaokrągloną główką, RESET schowany 0,4 mm w ścianie (pkt 48, 54)"""
    mx, my, mz = MP_D, MP_Y0, MP_Z; out = []
    for by, kind in zip(MP_BTN_Y, MP_BTN):
        c = (my + by, mz + 2.2)
        if kind == 'reset': head = cyl('x', c, 0.4, WALL + 0.6, PIN_R)
        else: head = cyl('x', c, -1.3, WALL + 0.6, PIN_R) + cyl('x', c, -2.0, -1.3, PIN_R - 0.6, 32, PIN_R) + cyl('x', c, -2.2, -2.0, PIN_R - 1.0, 32, PIN_R - 0.6)
        out.append(mp_Tm(head + cyl('x', c, WALL + 0.6, WALL + 1.2, 3.0) + cyl('x', c, WALL + 1.2, mx - 1.4, 1.5)))
    return out
def button_marks():
    """oznaczenia wgłębione 0,6 mm obok popychaczy, z przodu każdego: ○ RESET, ▲ UP, ▼ DOWN (pkt 54)"""
    out = []
    for by, kind in zip(MP_BTN_Y, MP_BTN):
        p = mp_T((0.0, MP_Y0 + by, MP_Z + 2.2)); y, z = p[1], p[2] - 6.8; a0, a1 = W - 0.6, W + 1
        if kind == 'reset': out.append(cyl('x', (y, z), a0, a1, 1.8, 32) - cyl('x', (y, z), a0 - 1, a1 + 1, 1.0, 32))
        else:
            sg = 1 if kind == 'up' else -1
            pts = [(y + sg * 1.6, z), (y - sg * 1.2, z - 1.8), (y - sg * 1.2, z + 1.8)]
            out.append(m3d.Manifold.batch_hull([cyl('x', q, a0, a1, 0.25, 12) for q in pts]))
    return U(out)

def clamp():
    """listewka blokująca na dnie za płytkami czujników; 2 wkręty M3 od spodu we wkładki (pkt 39)"""
    xs = [x for k, x in VERT]; c = box(min(xs) - 3.5, WALL + 0.05, CLAMP_Z[0], max(xs) + 3.5, WALL + CLAMP_H, CLAMP_Z[1])
    for xc, zc in clamp_screws(): c = c - cyl('y', (xc, zc), WALL - 0.1, WALL + CLAMP_H + 0.1, 2.0)
    return c
BASE_H, BASE_Z = 8.0, (-22.2, 49.0)          # wysunięta 15 mm dalej do przodu niż w v1.0 (stateczność)
PAD_Z = (-13.2, 39.5)                          # podkładki gumowe: przednie przy przedniej krawędzi podstawy
def base():
    """odcinek podstawy 160 mm (3 panele: 2 szt., 2 panele: 1 szt.): spina dwa moduły od spodu, z przodu podpiera plexi, a rant 2,5 mm trzyma ją
    przed wysunięciem (działa także, gdyby taśma puściła);
    wkładki M3 od góry, wkręty M3 × 10 z wnętrza; gniazda Ø13 × 0,8 na podkładki 1,6 mm"""
    m = m3d.Manifold.prism(rrect(0.4, BASE_Z[0], 159.6, BASE_Z[1], 4.0), 0.0, BASE_H).rotate([90, 0, 0])      # (x, y, z) -> (x, -z, y)
    for x in (8.0, 152.0):
        for z in (12.0, 36.0): m = m - cyl('y', (x, z), -6.4, 0.1, 2.0)
    m = m + box(4.4, -0.05, -7.2, 155.6, 2.5, -TAPE - PLX - 0.2)
    for x in (24.0, 136.0):
        for z in PAD_Z: m = m - cyl('y', (x, z), -BASE_H - 0.1, -BASE_H + 0.8, 6.5, 40)
    return m
def jig():
    """przymiar do klejenia plexi (2 szt., na górne rogi): opiera się o ryfle i ustawia płytę"""
    a = 0.2; b = RIB_H + 0.15
    m = box(-7.0, H - 45.0, -TAPE - PLX + 0.5, 45.0, H + 7.0, 12.0)
    m = m - rprism(-GL - a, -20.0, W, H + GL + a, R + GL + a, -10.0, -0.25) - rprism(-b, -20.0, W, H + b, R + b, -0.26, 20.0)
    return m - box(12.0, H - 60.0, -10.0, 60.0, H - 12.0, 20.0)
def dowel(): return cyl('x', (0, 0), -4.8, 4.8, 1.6 - FIT / 2)

def parts_list():
    """(nazwa, bryła w układzie obudowy, liczba sztuk, czy do druku)"""
    S, C = split(shell()), split(back_cover()); P = []
    for i, n in enumerate(MOD_NAMES):
        if n != 'srodkowy': P.append((f'modul_{n}', S[i], 1, True)); continue
        P.append(('modul_srodkowy_dol', S[i] ^ box(-9, -9, -9, W + 9, 100.0, D + 9), 1, True)); P.append(('modul_srodkowy_gora', S[i] ^ box(-9, 100.0, -9, W + 9, H + 9, D + 9), 1, True))   # łączą je słupki
    for i, n in enumerate(MOD_NAMES): P.append((f'pokrywa_{n}', C[i], 1, True))
    P += [('slupek_skrajny_prawy', bar(0), 1, True), ('slupek_skrajny_lewy', bar(NP), 1, True), ('slupek_laczenie', bar(1), NP - 1, True)]
    P += [('podstawa_160', base().translate([BASE_X[0], 0, 0]), NP - 1, True), ('wspornik_matrix_portal', mp_bracket(), 1, True), ('grzebien_popychaczy', comb(), 1, True), ('listewka_blokujaca_czujniki', clamp(), 1, True)]
    P += [(f'popychacz_{k}', p, 1, True) for k, p in zip(('DOWN', 'UP', 'RESET'), button_pins())]
    P += [('kolek_3mm', dowel(), 2 * (NP - 1), True), ('przymiar_do_klejenia_plexi', jig(), 2, True), ('plexi_front', plexi(), 1, False)]
    return P

if __name__ == '__main__':
    import trimesh, sys
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'stl', f'{NP}_panele')
    os.makedirs(out, exist_ok=True); tot = 0
    for n, m, q, pr in parts_list():
        if not pr: continue
        g = m.to_mesh(); tm = trimesh.Trimesh(np.asarray(g.vert_properties)[:, :3], np.asarray(g.tri_verts)); tm.export(f'{out}/{n}.stl')
        print(f'{n:32s} x{q}', np.round(tm.bounds[1] - tm.bounds[0], 1), 'szczelna' if tm.is_watertight else 'NIESZCZELNA', len(m.decompose()), round(m.volume() * 1.27 / 1000, 1), 'g'); tot += q * m.volume() * 1.27 / 1000
    print('masa pełnych brył', round(tot), 'g;  obrys', W + 2 * RIB_H, H + RIB_H, D + TAPE + PLX)
