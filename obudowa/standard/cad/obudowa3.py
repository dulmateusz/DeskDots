"""DeskDots – obudowa v3.7 (modułowa: 2 albo 3 panele).
v3.6 → v3.7 (pkt 74): jedna plexi na wszystkie panele, wklejana od przodu, na równo z obudową.
v3.5 → v3.6 (pkt 65–73): wymiary z pomiarów prawdziwych paneli, taśm i płytek.
v3.4 → v3.5 (pkt 62): wspornik MP – zgrubienia i pas przy zaczepach z pełnego materiału, kropki tylko w cienkiej płycie.
v3.3 → v3.4 (pkt 58–61): przepusty i pogłębienia okrągłe, kropki na całym wsporniku MP, pełne otwory pod MP, mostki na opaski poza płytkami.
v3.2 → v3.3 (POPRAWKI_CAD.md pkt 45–57): kropki dna komory w sekcjach, logo przy ścianie, podparcie TSL2591, popychacze
UP/DOWN wystające + RESET schowany + oznaczenia ○▲▼, kropki we wsporniku MP, tulejki pokrywy jednakowe z żebrami 45°,
odciążenie przewodu zasilania, pianka uszczelniająca komorę, otwory poziome w kształcie kropli, jeden luz FIT.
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
D = 54.0                          # pkt 71: miejsce na wtyczkę taśmy nad Matrix Portalem
R = 8.0
WALL = 2.6
LIP = 2.4
PLX = 3.0
TAPE = 0.5                        # taśma VHB między plexi a rantem
PM, PG = 5.0, 0.5                 # gniazdo plexi: o ile szersze od pola paneli, luz plexi na stronę
PZ1 = PLX + TAPE                  # głębokość gniazda (3,5) – plexi na równo z czołem
RIM = 6.0                         # tył rantu, do którego klei się plexi
PZ0 = PZ1 + 0.5                   # czoło paneli (4,0): 1 mm za plexi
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
def rbox(x0, y0, z0, x1, y1, z1, r, n=24):
    s = m3d.Manifold.sphere(r, n); P = []
    for x in (x0 + r, x1 - r):
        for y in (y0 + r, y1 - r):
            for z in (z0 + r, z1 - r): P.append(s.translate([x, y, z]))
    return m3d.Manifold.batch_hull(P)
def rprism(x0, y0, x1, y1, r, z0, z1, n=48): return m3d.Manifold.batch_hull([cyl('z', (x, y), z0, z1, r, n) for x in (x0 + r, x1 - r) for y in (y0 + r, y1 - r)])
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
AIR_X = (WALL, 92.9)                          # komora powietrza – prawy koniec listwy (z przodu)
AX1 = AIR_X[1]                                # przegroda: x 91,1–92,9, pod żebrem między kropkami pokrywy
FOOT_X = (100.0, W - 100.0)
SIZES = {'apds': (25.4, 17.78), 'tsl': (25.4, 17.78), 'ld': (22.0, 16.0), 'bme': (25.4, 17.78), 'sht': (25.4, 17.78), 'scd': (25.4, 22.86), 'hub': (25.4, 17.78), 'ina': (25.4, 20.32)}
H4 = [(2.54, 2.54), (2.54, 15.24), (22.86, 2.54), (22.86, 15.24)]
HOLES = {'apds': H4, 'hub': H4, 'tsl': H4, 'ina': [(2.54, 17.78), (22.86, 17.78)]}
INA_REST = [(7.5, 5.5), (17.9, 5.5)]           # INA228 (pkt 63), zaciski do tyłu
FRONT_H = 3.3                                 # czujnik światła i gestów jak najbliżej okienka (gniazda QT mają 2,9 mm)
FLAT_H0 = 4.0
FLAT = [('hub', XL(128.0 + 25.4), 14.0), ('ina', XL(24.0 + 25.4), 5.0)]
# komora powietrza (pkt 75–80): płytki poziomo obok siebie, czujnikami w dół, długim bokiem w głąb; SHT45 w osobnej celi przy boku
AIRB = {'sht': (18.0, 8.0), 'scd': (48.7, 12.0), 'bme': (73.3, 12.0)}      # środek x, wysokość spodu płytki
AIR_Z0, PCB = 12.0, 1.6
BAF_X = (32.5, 34.1)                          # ścianka między celą SHT45 a SCD40 + BME688, pod żebrem między kropkami
ROOF_Y = (20.7, 21.9)                         # daszek komory; nad nim dwa kanały otwarte z boku i z tyłu, chłodzą półkę od spodu
CAB_Y, CAB_Z0, CAB_W = 18.5, 43.0, 3.2        # przepusty kabla QT w ściankach, otwarte od tyłu
SCR_R, SCR_HR, SCR_HD = 1.4, 2.7, 1.6         # śruby M2,5 od spodu: otwór, gniazdo na łeb
def air_holes(k):
    """narożniki płytki k: [(x, z, czy śruba)] – z przodu zaczepy (płytkę wsuwa się od tyłu), z tyłu 2 śruby od spodu z nakrętkami"""
    x, _ = AIRB[k]; w = SIZES[k][1]; b = w - 2.54
    return [(x + w / 2 - ly, AIR_Z0 + lx, sc) for lx, ly, sc in ((22.86, 2.54, 1), (22.86, b, 1), (2.54, 2.54, 0), (2.54, b, 0))]
MID_Y = (31.17, 32.37)                          # druga płyta: dzieli przelot na dwa kanały
# tył „Kropki” (pkt 81): jedna siatka przez wszystkie panele, łączenia pokryw i płyty komory wypadają między kropkami
GX, GY = PW / 30, 2 * (H / 2 - (SHELF[0] + SHELF[1]) / 2) / 26                 # podziałka w poziomie 5,33 i w pionie 5,23
BACK_ROWS = [((k + 0.5) * GY, 1.95 - 1.15 * ((17 - k) / 11.0) ** 1.1) for k in range(6, 18)]      # odległość od środka wysokości, promień
BACK_X = [XB[i] + (k + 0.5) * GX for i in range(NP) for k in range(30)]
KEY_X = (XB[0] + 18.67, XB[-1] - 18.67)       # dziurki na wkręt w gładkim środku pokrywy (pkt 38, 81)
KEY_Y = 118.0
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
LOGO_C = (38.0, CHIN / 2)                     # sama ozdoba, tyle od krawędzi, ile wysokości ma listwa; na wysokości okienka światła (pkt 80)
LOGO_DOTS = [(LOGO_C[0] + (i - 1) * 5.6, LOGO_C[1] + (0.5 - j) * 5.6, 1.75) for j in range(2) for i in range(3)]
# mostki na opaski: liczone od końców (moduły skrajne identyczne w 2p i 3p), poza obrysem huba i INA260 (pkt 60)
TIE_X = [AX1 + 30.0] + ([W / 2 + 14.0] if NP == 3 else []) + [XL(163.0), XL(76.0)]
STICKER = (64.0, 32.0)                        # naklejka (szer. × wys.) – wgłębienie 0,4 mm na środku pokrywy (2 panele: na lewej)
STICKER_C = (W / 2 if NP % 2 else XB[-1] - PW / 2, H / 2)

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

def air_posts():
    out = []
    for k, (x, y0) in AIRB.items():
        for hx, hz, sc in air_holes(k):
            if sc: out.append(cyl('y', (hx, hz), WALL - 0.1, y0, 2.4)); continue
            t = y0 + PCB + FIT; out += [box(hx - 2.4, WALL - 0.1, AIR_Z0 - 1.6, hx + 2.4, y0, AIR_Z0 + 3.0), box(hx - 2.4, y0 - 0.1, AIR_Z0 - 1.6, hx + 2.4, t + 1.4, AIR_Z0 - 0.2), box(hx - 2.4, t, AIR_Z0 - 0.3, hx + 2.4, t + 1.4, AIR_Z0 + 2.2)]
    relief = [box(x - SIZES[k][1] / 2 + 3.79, y0 - 1.4, AIR_Z0 - 0.2, x + SIZES[k][1] / 2 - 3.79, y0 + 0.01, AIR_Z0 + 27.0) for k, (x, y0) in AIRB.items()]     # miejsce na drobne elementy pod płytką
    return U(out) - U(relief)
def air_screws():
    h = [(hx, hz) for k in AIRB for hx, hz, sc in air_holes(k) if sc]
    return U([cyl('y', c, -1, 14.0, SCR_R) for c in h] + [cyl('y', c, -1, SCR_HD, SCR_HR) for c in h])
AIR_CELLS = ((R + 0.6, BAF_X[0] - 0.6), (BAF_X[1] + 0.6, min(AX1 - 1.8, FOOT_X[0] - 11.0) - 0.6))
def chamber_floor_dots():
    """kropki w dnie – osobna siatka w każdej celi, poza słupkami płytek"""
    av = [(hx - 2.1, hz - 2.1, hx + 2.1, hz + 2.1) for k in AIRB for hx, hz, sc in air_holes(k)]
    return [d for a, b in AIR_CELLS for d in dot_grid(a, b, R + 0.5, D - BACK - 3.2, 4.5, 1.5, avoid=av)]
def side_dots():
    """kropki w boku przy komorze: te same rzędy co w pokrywie; przy zaokrągleniu dna bez kropek"""
    zc = (R + D - BACK) / 2; return [(H / 2 - dy, zc + (i - 3) * GX, 1.95) for dy, r in BACK_ROWS for i in range(7) if R + 3 < H / 2 - dy < SHELF[0]]
def back_dots(): return [(x, H / 2 + q * dy, r) for x in BACK_X for dy, r in BACK_ROWS for q in (-1, 1)]

def win_cut(c, rr=1.0, n=6):   # okienko czujnika Ø7 z zaokrągleniem 1 mm od zewnątrz
    m = cyl('z', c, -1, WALL + 1, WIN_R, 48)
    f = lambda z: WIN_R + rr - math.sqrt(max(rr * rr - (rr - z) ** 2, 0.0))
    for i in range(n):
        z0, z1 = i / n * rr, (i + 1) / n * rr
        m = m + cyl('z', c, z0 - (0.01 if i == 0 else 0.0), z1, f(z0), 48, f(z1))
    return m

CT_L = 14.0                                   # wszystkie tulejki pokrywy jednakowe (pkt 50)
def cover_tube(x, yc, yw):
    """tulejka pod wkręt pokrywy: walec + mostek do ściany (yw) + żebro 45° od przodu – druk bez podpór"""
    z0 = D - BACK - CT_L; sg = 1 if yw > yc else -1
    t = cyl('z', (x, yc), z0, D - BACK, CT_R) + box(x - CT_R, min(yc, yw + sg * 0.5), z0, x + CT_R, max(yc, yw + sg * 0.5), D - BACK)
    wall = box(x - CT_R, min(yw - sg * 0.2, yw + sg * 0.5), z0 - 8.0, x + CT_R, max(yw - sg * 0.2, yw + sg * 0.5), z0 - 7.8)
    g = m3d.Manifold.batch_hull([cyl('z', (x, yc), z0, z0 + 0.2, CT_R), box(x - CT_R, min(yc, yw), z0, x + CT_R, max(yc, yw), z0 + 0.2), wall])
    return t + (g ^ box(x - CT_R - 1, min(yw, yw - sg * 3.6), z0 - 9, x + CT_R + 1, max(yw, yw - sg * 3.6), z0 + 0.3))   # żebro tylko przy ścianie – nie wchodzi w płytki
# pianka uszczelniająca komorę od tyłu (pkt 52): pas na przegrodzie i na tylnej krawędzi dolnej półki, 1,4 mm (EPDM 2 mm ściśnięta)
CH_FOAM = [(AX1 - 1.8, WALL + 2.5, D - BACK - 1.4, AX1, SHELF[0] + 0.1), (WALL + 2.5, SHELF[0], D - BACK - 1.4, AX1, SHELF[1] - 0.2),
           (BAF_X[0], WALL + 2.5, D - BACK - 1.4, BAF_X[1], ROOF_Y[0] + 0.1), (WALL + 2.5, ROOF_Y[0], D - BACK - 1.4, AX1 - 1.7, ROOF_Y[1])]
def chamber_foam(): return U([box(c[0], c[1], c[2], c[3], c[4], D - BACK - 0.05) for c in CH_FOAM])
def shell():
    s = rbox(0, 0, 0, W, H, D + R, R)
    s = s - box(-1, -1, D - BACK, W + 1, H + 1, D + R + 1)          # skorupa kończy się na z 47, pokrywa 47–50 na całym obrysie
    s = s - rbox(WALL, WALL, WALL, W - WALL, H - WALL, D + R, max(R - WALL, 1.5))
    s = s + box(WALL - 0.1, CHIN - PM - 1.2, WALL - 0.1, W - WALL + 0.1, H - WALL + 0.1, RIM)      # rant pod plexi
    s = s - box(X0 - 0.3, CHIN - 0.3, -1, W - X0 + 0.3, CHIN + PW + 0.3, RIM + 0.01)      # pełne okno na panele
    sh = box(WALL, SHELF[0], LIP, W - WALL, SHELF[1], D - BACK - 0.4)
    for xb in SPLITS: sh = sh - box(xb - BAR_HW - 0.6, SHELF[0] - 1, TAB_Z[0] - 0.4, xb + BAR_HW + 0.6, SHELF[1] + 1, D)
    sh = sh - box(XL(70.0), SHELF[0] - 1, 30.0, XL(50.0), SHELF[1] + 1, D)      # przepust otwarty od tyłu: przejdzie kątowa wtyczka USB-C (pkt 72)
    s = s + sh
    s = s + (box(AX1 - 1.8, WALL, WALL, AX1, SHELF[0], D - BACK - 0.4))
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
    # okienka (Ø7, zaokrąglone) i logo = 6 otworów na wylot
    s = s - win_cut(APDS_C) - win_cut(TSL_C)
    s = s - dots_cut(LOGO_DOTS, 'z', -1, 0.6, 24)                       # ozdoba: wgłębienie 0,6 mm
    # komora: daszek, ścianka, słupki płytek, kropki w dnie i szczeliny w boku
    zc = D - BACK - 0.4
    s = s + box(WALL - 0.1, ROOF_Y[0], WALL - 0.1, AX1 - 0.9, ROOF_Y[1], zc) + box(WALL - 0.1, MID_Y[0], WALL - 0.1, AX1 - 0.9, MID_Y[1], zc) + box(BAF_X[0], WALL - 0.1, WALL - 0.1, BAF_X[1], ROOF_Y[0] + 0.1, zc)
    s = s + air_posts()
    for a, b in ((BAF_X[0] - 1, BAF_X[1] + 1), (AX1 - 2.8, AX1 + 1)): s = s - box(a, CAB_Y - CAB_W / 2, CAB_Z0, b, CAB_Y + CAB_W / 2, D)
    s = s - U([box(c[0] - 0.01, c[1], c[2], c[3] + 0.01, c[4], D) for c in CH_FOAM])
    s = s - dots_cut(chamber_floor_dots(), 'y', -1, WALL + 1) - air_screws()
    s = s - dots_cut(side_dots(), 'x', -1, WALL + 1)
    for k, c in (('apds', APDS_C), ('tsl', TSL_C)):
        for lx, ly in HOLES[k]:
            x, y = front_xy(k, c, lx, ly)
            s = s + cyl('z', (x, y), WALL - 0.1, WALL + FRONT_H, 2.4) - cyl('z', (x, y), 1.2, WALL + FRONT_H + 0.1, 1.05)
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
    s = s - rprism(X0 - PM, CHIN - PM, W - X0 + PM, CHIN + PW + PM, 3.0, -1.0, PZ1)          # gniazdo plexi od przodu
    return s

def back_cover():
    c = rbox(0, 0, 0, W, H, D + R, R) - box(-1, -1, -1, W + 1, H + 1, D - BACK) - box(-1, -1, D, W + 1, H + 1, D + R + 1)
    c = c ^ box(-1, -1, -1, W + 1, H + 1, D + 1)
    ring = box(WALL + 0.4, WALL + 0.4, D - BACK - 2, W - WALL - 0.4, H - WALL - 0.4, D - BACK) - box(WALL + 2.4, WALL + 2.4, D - BACK - 3, W - WALL - 2.4, H - WALL - 2.4, D - BACK + 0.1)
    for x in COVER_TOP: ring = ring - cyl('z', (x, CT_YT), D - BACK - 3, D - BACK + 0.1, CT_R + FIT + 0.1)
    for x in COVER_BOT: ring = ring - cyl('z', (x, CT_YB), D - BACK - 3, D - BACK + 0.1, CT_R + FIT + 0.1)
    ring = ring - box(PWR_X - 5, -1, D - BACK - 3, PWR_X + 5, WALL + 3, D)
    c = c + ring
    for xe in KEY_X:                                   # dziurka od klucza w pokrywie + kieszeń od środka (pkt 38)
        pocket = box(xe - 7.0, KEY_Y - 7.5, D - BACK - 5.0, xe + 7.0, KEY_Y + 14.5, D - BACK + 0.1) - box(xe - 5.6, KEY_Y - 6.1, D - BACK - 3.8, xe + 5.6, KEY_Y + 13.1, D - BACK + 0.2)
        c = c + pocket
    c = c - dots_cut(back_dots(), 'z', D - BACK - 3, D + 1, 14)
    for x in COVER_TOP: c = c - cyl('z', (x, CT_YT), D - BACK - 4, D + 1, 1.7)
    for x in COVER_BOT: c = c - cyl('z', (x, CT_YB), D - BACK - 4, D + 1, 1.7)
    for xe in KEY_X: c = c - cyl('z', (xe, KEY_Y), D - BACK - 0.5, D + 1, 4.6) - box(xe - 2.2, KEY_Y, D - BACK - 0.5, xe + 2.2, KEY_Y + 9.0, D + 1) - cyl('z', (xe, KEY_Y + 9.0), D - BACK - 0.5, D + 1, 2.2)
    c = c - (cyl('z', (PWR_X, 4.5), D - BACK - 4, D + 1, 4.0) + box(PWR_X - 4.0, -1, D - BACK - 4, PWR_X + 4.0, 4.5, D + 1))
    (sx, sy), (scx, scy) = STICKER, STICKER_C
    c = c - rprism(scx - sx / 2, scy - sy / 2, scx + sx / 2, scy + sy / 2, 2.0, D - 0.4, D + 1)
    return c

def split(m):
    e = [-1.0] + list(SPLITS) + [W + 1]
    return [m ^ box(e[i], -1, -1, e[i + 1], H + 20, D + R + 1) for i in range(len(e) - 1)]
MOD_NAMES = ('prawy', 'srodkowy', 'lewy') if NP == 3 else ('prawy', 'lewy')       # wg rosnącego x (z przodu: prawy ma małe x)

def plexi():
    """jedna płyta 3 mm wklejana od przodu, na równo z czołem"""
    return rprism(X0 - PM + PG, CHIN - PM + PG, W - X0 + PM - PG, CHIN + PW + PM - PG, 2.5, 0.0, PLX)
def tape():   # VHB 0,5 × 4 mm na rancie dookoła
    a, b = PM - PG - 0.2, 0.5
    return box(X0 - a, CHIN - a, PLX, W - X0 + a, CHIN + PW + a, PZ1) - box(X0 - b, CHIN - b, PLX - 1, W - X0 + b, CHIN + PW + b, PZ1 + 1)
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
            p = mp_T((XB[0] + dx, MP_Y0 + y, 0)); b = b - cyl('z', (p[0], p[1]), BAR_Z[1] - 7, BAR_Z[1] + 0.1, 2.0)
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
    p = p + box(xb + 0.5, ya, TAB_Z[0], mx + 7.8, ya + 6.0, TAB_Z[0] + 3.5) + box(mx - 0.5, my + 45.2, mz - 5.0, mx + 7.8, ya + 6.0, TAB_Z[0] + 3.5) - cyl('z', (xb + 4, ya + 3.0), TAB_Z[0] - 1, TAB_Z[0] + 4, 1.7)     # zaczep 3,5 mm (wkręt M3 × 8 wchodzi 4,5 mm)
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

def air_hardware():
    """śruby M2,5 z nakrętkami (do złożenia i kontroli): 16 mm przy SCD40 i BME688, 12 mm przy SHT45"""
    out = []
    for k, (x, y0) in AIRB.items():
        L = 12.0 if k == 'sht' else 16.0
        for hx, hz, sc in air_holes(k):
            if sc: out.append(cyl('y', (hx, hz), 0.0, SCR_HD - 0.02, 2.3) + cyl('y', (hx, hz), SCR_HD - 0.1, SCR_HD + L, 1.2) + (cyl('y', (hx, hz), y0 + PCB + 0.02, y0 + PCB + 2.0, 2.75, 6) - cyl('y', (hx, hz), y0, y0 + 5, 1.15)))
    return out
def foot(tilt=0.0, frame='housing'):
    """nóżka prosta (tilt = 0) albo pochylona do tyłu o tilt°; 2 gniazda Ø13 × 0,8 na podkładki gumowe od spodu.
    frame='table' – do druku (spód płaski na stole), 'housing' – w układzie obudowy (do złożenia)."""
    hs = rbox(-40, 0, 0, 40, H, D + R, R) - box(-40, -1, D, 40, H + 1, D + R + 1)
    holes = U([cyl('y', (0, zf), -7.0, 0.1, 2.0) for zf in (12.0, 36.0)])
    rot = (lambda m: m.rotate([tilt, 0, 0])) if tilt else (lambda m: m)
    blk = rot(rbox(-11, -16, -4, 11, 12, D + 6, 4.0)); b = blk.bounding_box()
    if tilt: blk = m3d.Manifold.batch_hull([blk, rbox(-11, b[1], b[2] + 2, 11, b[1] + 4.0, b[5] - 2, 2.0)])
    f = blk - rot(hs) - rot(holes)
    bb = f.bounding_box(); y0 = bb[1]
    for zp in (bb[2] + 10.0, bb[5] - 10.0): f = f - cyl('y', (0, zp), y0 - 1, y0 + 0.8, 6.5, 32)
    return f.rotate([-tilt, 0, 0]) if (tilt and frame == 'housing') else f
def dowel(): return cyl('x', (0, 0), -4.8, 4.8, 1.6 - FIT / 2)

if __name__ == '__main__':
    import trimesh, sys
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'stl', f'{NP}_panele')
    os.makedirs(out, exist_ok=True)
    def save(n, m):
        g = m.to_mesh(); tm = trimesh.Trimesh(np.asarray(g.vert_properties)[:, :3], np.asarray(g.tri_verts)); tm.export(f'{out}/{n}.stl')
        print(n, np.round(tm.bounds[1] - tm.bounds[0], 1), tm.is_watertight, len(tm.faces))
    S = split(shell()); C = split(back_cover())
    for i, n in enumerate(MOD_NAMES): save(f'modul_{n}', S[i]); save(f'pokrywa_{n}', C[i])
    for k in range(NP + 1): save(f'slupek_{k+1}', bar(k))
    save('plexi', plexi())
    save('wspornik_matrix_portal', mp_bracket()); save('nozka_prosta', foot()); save('nozka_pochylona_6st', foot(6.0, 'table')); save('kolek_3mm', dowel())
    save('grzebien_popychaczy', comb())
    save('pianka_komory_wzor_EPDM', chamber_foam())
    for i, p in enumerate(button_pins()): save(f'popychacz_{i+1}', p)
    print('W x H x D', W, H, D)
