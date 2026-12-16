"""DeskDots – obudowa v2 (biała, zaokrąglona, mleczna plexi z przodu, listwa czujników pod ekranami, plaster miodu).
Układ: x w prawo, y w górę, z w głąb (czoło z = 0, tył z = D). Wymiary w mm.
Druk: dwie połówki (lewa / prawa, każda < 256 mm) + dwie pokrywy tylne. Kolor: biały; logo jako wkładki w kolorze."""
import math, numpy as np
import manifold3d as m3d

# ---------- wymiary główne ----------
PW, NP = 160.0, 3                 # panel 160 x 160, trzy obok siebie
SIDE, TOP, CHIN = 12.0, 12.0, 38.0
W = 2 * SIDE + NP * PW            # 504
H = CHIN + PW + TOP               # 210
D = 50.0                          # głębokość
R = 8.0                           # zaokrąglenie krawędzi
WALL = 2.6                        # ścianki
LIP = 2.4                         # przednia ramka przed plexi
PLX = 3.0                         # plexi mleczna (opal) 3 mm
PZ0 = LIP + PLX + 0.6             # czoło paneli
PT = 13.0                         # grubość panelu P2.5 (zmierz swoje!)
RAILZ = (PZ0 + PT, PZ0 + PT + 4)  # profile, do których przykręcone są panele
BACK = 3.0                        # pokrywa tylna
X0 = SIDE                         # lewa krawędź paneli
SPLITS = (X0 + PW, X0 + 2 * PW)    # podział na 3 części przy złączach paneli (172 / 160 / 172 mm – każda mieści się na stole 220 mm)
# otwory montażowe panelu (gwintowane tuleje M3 z tyłu panelu) – przybliżone ze zdjęcia, zmierz i popraw
PANEL_SCREWS = [(9.0, 37.5), (151.0, 37.5), (9.0, 122.5), (151.0, 122.5)]

def box(x0, y0, z0, x1, y1, z1): return m3d.Manifold.cube([x1 - x0, y1 - y0, z1 - z0]).translate([x0, y0, z0])
def cyl(ax, c, a0, a1, r, n=40):
    m = m3d.Manifold.cylinder(a1 - a0, r, r, n)
    if ax == 'z': return m.translate([c[0], c[1], a0])
    if ax == 'x': return m.rotate([0, 90, 0]).translate([a0, c[0], c[1]])
    if ax == 'y': return m.rotate([-90, 0, 0]).translate([c[0], a0, c[1]])
def rbox(x0, y0, z0, x1, y1, z1, r, n=24):
    s = m3d.Manifold.sphere(r, n); P = []
    for x in (x0 + r, x1 - r):
        for y in (y0 + r, y1 - r):
            for z in (z0 + r, z1 - r): P.append(s.translate([x, y, z]))
    return m3d.Manifold.batch_hull(P)
def hexes(u0, u1, v0, v1, r=3.0, gap=1.5):
    """2D plaster miodu (komórki o promieniu r) w prostokącie u0..u1 x v0..v1"""
    dx = math.sqrt(3) * r + gap; dy = 1.5 * r + gap * math.sqrt(3) / 2; polys = []
    j = 0; v = v0 + r
    while v <= v1 - r + 1e-6:
        u = u0 + r * math.sqrt(3) / 2 + (dx / 2 if j % 2 else 0)
        while u <= u1 - r * math.sqrt(3) / 2 + 1e-6:
            polys.append([(u + r * math.cos(math.radians(30 + 60 * k)), v + r * math.sin(math.radians(30 + 60 * k))) for k in range(6)])
            u += dx
        v += dy; j += 1
    return m3d.CrossSection.even_odd([np.array(p, float) for p in polys]) if polys else None
def hex_z(u0, u1, v0, v1, z0, z1, **k):   # kratka w ścianie prostopadłej do z (tył)
    c = hexes(u0, u1, v0, v1, **k); return c.extrude(z1 - z0).translate([0, 0, z0])
def hex_x(z0, z1, y0, y1, x0, x1, **k):   # kratka w ścianie bocznej (u = z, v = y)
    c = hexes(z0, z1, y0, y1, **k); return c.extrude(x1 - x0).rotate([0, 90, 0]).rotate([0, 0, 0]).translate([x0, 0, 0]).mirror([0, 0, 0]) if False else _hx(c, x0, x1)
def _hx(c, x0, x1):
    m = c.extrude(x1 - x0)                 # u -> z, v -> y, extrude -> x
    V = m.to_mesh(); p = np.asarray(V.vert_properties)[:, :3].copy()
    q = np.c_[p[:, 2] + x0, p[:, 1], p[:, 0]]
    return m3d.Manifold(m3d.Mesh(vert_properties=q.astype(np.float32), tri_verts=np.asarray(V.tri_verts)[:, ::-1].astype(np.uint32)))
def hex_y(u0, u1, z0, z1, y0, y1, **k):   # kratka w spodzie (u = x, v = z)
    c = hexes(u0, u1, z0, z1, **k); m = c.extrude(y1 - y0)
    V = m.to_mesh(); p = np.asarray(V.vert_properties)[:, :3].copy()
    q = np.c_[p[:, 0], p[:, 2] + y0, p[:, 1]]
    return m3d.Manifold(m3d.Mesh(vert_properties=q.astype(np.float32), tri_verts=np.asarray(V.tri_verts)[:, ::-1].astype(np.uint32)))

# ---------- rozmieszczenie elementów (wspólne dla obudowy, złożenia i rysunków) ----------
CHIN_Y = (WALL, CHIN - 2.0)                     # komora listwy pod ekranami
SHELF = (CHIN - 2.0, CHIN)                      # półka oddzielająca listwę od paneli
# czujniki patrzące do przodu – w listwie pod ekranami
LD_C = (70.0, CHIN / 2)                          # radar LD2410C (za ścianką 1,2 mm)
APDS_C = (W / 2 - 78.0, CHIN / 2)                # gesty – okienko Ø7 po lewej od logo
TSL_C = (W / 2 + 78.0, CHIN / 2)                 # światło – okienko Ø6 po prawej od logo
HUB_C = (W / 2, CHIN / 2)                        # hub STEMMA QT za logo
# komora powietrza – prawy koniec listwy, kratka w prawym boku i od spodu
AIR_X = (W - 92.0, W - WALL)
# Matrix Portal S3 – przy lewej ścianie, przyciski i USB-C w lewym boku
MP_POS = (WALL + 0.8, CHIN + 70.0, 31.0)        # (x lewej krawędzi płytki, y dolnej krawędzi, z spodu płytki)
MP_BTN_Y = (18.5, 28.5, 38.5)                    # przyciski RESET / UP / DOWN – od dolnej krawędzi płytki (model Adafruit)
MP_USB_Y = (4.0, 13.0)
MP_HOLES = [(7.62, 15.88), (48.26, 15.88), (7.62, 35.56), (48.26, 35.56)]  # otwory M2.5 na płytce (z modelu Adafruit 5778)
# INA260 (Adafruit 4226, 22,86 x 22,86 mm, 2 otwory Ø2,5 u góry co 17,78 mm) – na pokrywie tylnej obok przelotu zasilania,
# elementami (zacisk 5,08 mm Vin+/Vin−, złącze 8 pinów) do środka; tył płytki na z = INA_ZB, słupki z pokrywy
INA_W = 22.86
INA_POS = (54.0, CHIN + 6.0)                     # (x lewej krawędzi, y dolnej krawędzi) – zacisk u góry, piny u dołu nad przelotem w półce
INA_ZB = D - BACK - 5.0                          # tył płytki 5 mm przed pokrywą (miejsce na końcówki pinów)
INA_HOLES = [(2.54, 20.32), (20.32, 20.32)]      # lokalnie, od lewego dolnego rogu (widok od strony elementów)
INA_REST = [(5.0, 6.5), (17.86, 6.5)]            # podpórki bez wkrętu przy dolnej krawędzi
def ina_world(lx, ly):                           # płytka odwrócona (elementy do przodu): lokalne x -> świat w lewo
    return (INA_POS[0] + INA_W - lx, INA_POS[1] + ly)
# otwory montażowe płytek (z modeli Adafruit / rysunków): Ø2,5 mm, M2.5
H4 = [(2.54, 2.54), (2.54, 15.24), (22.86, 2.54), (22.86, 15.24)]
HOLES = {'apds': H4, 'bme': H4, 'sht': H4, 'hub': H4, 'scd': [(2.54, 2.54), (2.54, 20.32), (22.86, 2.54), (22.86, 20.32)],
         'tsl': [(2.54, 13.97), (16.51, 13.97)], 'ld': []}   # TSL2591 19,05 x 16,51 (2 otwory u góry); LD2410C 22 x 16 – bez otworów (prowadnice)
SIZES = {'apds': (25.4, 17.8), 'tsl': (19.05, 16.51), 'ld': (22.0, 16.0), 'bme': (25.4, 17.8), 'sht': (25.4, 17.8), 'scd': (25.4, 22.9), 'hub': (25.4, 17.8)}
FRONT_Z = None  # ustawiane niżej
FLAT_H0 = 4.0                                   # płytki leżące: 4 mm nad dnem na słupkach
def front_xy(k, c, lx, ly):                     # płytka stojąca czujnikiem do przodu (obrót 180° wokół y)
    w, h = SIZES[k]; return (c[0] + w / 2 - lx, c[1] - h / 2 + ly)
def flat_xz(x, z, d, lx, ly):                   # płytka leżąca czujnikiem do góry
    return (x + lx, z + d - ly)

AX0 = AIR_X[0] + 4
FLAT = [('bme', AX0, 8.0), ('sht', AX0 + 28.5, 8.0), ('scd', AX0 + 57.0, 8.0), ('hub', HUB_C[0] - 12.7, 18.0)]
COVER_SCREWS = [(x, y) for x in (WALL + 7, SPLITS[0] - 14, SPLITS[0] + 14, SPLITS[1] - 14, SPLITS[1] + 14, W - WALL - 7) for y in (WALL + 7, H - WALL - 7) if not (x > AIR_X[0] and y < CHIN)]   # w komorze powietrza bez tulei
def logo2d(size=11.0):
    """Napis DeskDots (DejaVu Sans Bold) + 6 kropek logo; zwraca (napis, kropki żółte, kropki szare) jako CrossSection, wyśrodkowane w (0,0)."""
    from matplotlib.textpath import TextPath
    from matplotlib.font_manager import FontProperties
    tp = TextPath((0, 0), 'DeskDots', size=size, prop=FontProperties(family='DejaVu Sans', weight='bold'))
    polys = [p for p in tp.to_polygons() if len(p) > 2]
    txt = m3d.CrossSection.even_odd([np.array(p, float) for p in polys])
    b = txt.bounds(); tw, th = b[2] - b[0], b[3] - b[1]
    dot_r, step = size * 0.17, size * 0.44; gw = 2 * step + 2 * dot_r; gap = size * 0.45; total = gw + gap + tw
    ox = -total / 2; oy = -th / 2 - b[1]
    txt = txt.translate([ox + gw + gap - b[0], oy])
    yel, gry = [], []
    for i in range(6):
        cx = ox + dot_r + (i % 3) * step; cy = (step / 2 if i < 3 else -step / 2)
        circ = m3d.CrossSection.circle(dot_r, 28).translate([cx, cy])
        (yel if (i % 3 + i // 3) % 2 == 0 else gry).append(circ)
    return txt, m3d.CrossSection.batch_boolean(yel, m3d.OpType.Add), m3d.CrossSection.batch_boolean(gry, m3d.OpType.Add), total
LOGO_C = (W / 2, CHIN / 2)
LOGO_DEPTH = 0.8

def shell():
    """Cała skorupa (przed podziałem): zaokrąglona, pusta, otwarta z tyłu, z oknem na plexi i panele."""
    s = rbox(0, 0, 0, W, H, D + R, R)                                   # +R: tył przycięty płasko
    s = s - box(-1, -1, D, W + 1, H + 1, D + R + 1)
    s = s - rbox(WALL, WALL, WALL, W - WALL, H - WALL, D + R, max(R - WALL, 1.5))
    # okno z przodu (ramka 2 mm nachodzi na krawędź paneli) + kieszeń na plexi
    s = s - box(X0 + 2, CHIN + 2, -1, W - X0 - 2, CHIN + PW - 2, LIP + 0.01)
    s = s - box(X0 - 1, CHIN - 1, LIP, W - X0 + 1, CHIN + PW + 1, LIP + PLX + 0.3)
    # półka nad listwą (oddziela czujniki od ciepła paneli) i przegroda komory powietrza
    s = s + box(WALL, SHELF[0], LIP, W - WALL, SHELF[1], D - BACK - 0.4)
    s = s + box(AIR_X[0], WALL, WALL, AIR_X[0] + 1.8, SHELF[0], D - BACK - 0.4)
    # profile pod panele: 2 poziome szyny na całą szerokość, z otworami na śruby M3 do tulei panelu
    for sy in (PANEL_SCREWS[0][1], PANEL_SCREWS[2][1]):
        y = CHIN + sy
        s = s + box(WALL, y - 6, RAILZ[0], W - WALL, y + 6, RAILZ[1])
        for i in range(NP):
            for sx in (PANEL_SCREWS[0][0], PANEL_SCREWS[1][0]):
                s = s - cyl('z', (X0 + i * PW + sx, y), RAILZ[0] - 1, RAILZ[1] + 1, 1.7)
    # pionowe żebra przy łączeniach paneli (sztywność, prowadzenie)
    for i in range(1, NP):
        x = X0 + i * PW
        s = s + box(x - 1.2, CHIN, RAILZ[0], x + 1.2, CHIN + PW, RAILZ[1])
    # --- listwa: radar za cienką ścianką, okienka czujników, logo ---
    s = s - box(LD_C[0] - 14, LD_C[1] - 10, -0.0 + 1.2, LD_C[0] + 14, LD_C[1] + 10, WALL + 0.01)   # ścianka 1,2 mm przed radarem
    s = s - cyl('z', APDS_C, -1, WALL + 1, 3.5)
    s = s - cyl('z', TSL_C, -1, WALL + 1, 3.0)
    txt, yel, gry, _ = logo2d()
    for c in (txt, yel, gry):
        s = s - c.extrude(LOGO_DEPTH + 0.01).translate([LOGO_C[0], LOGO_C[1], -0.01])
    # komora powietrza: plaster miodu w prawym boku i od spodu + z przodu (mały pas)
    s = s - _hx(hexes(8, D - BACK - 6, WALL + 4, SHELF[0] - 3, r=2.6, gap=1.3), W - WALL - 1, W + 1)
    s = s - hex_y(AIR_X[0] + 6, AIR_X[1] - 6, 8, D - BACK - 6, -1, WALL + 1, r=2.6, gap=1.3)
    s = s - hex_z(AIR_X[0] + 8, AIR_X[1] - 10, WALL + 7, SHELF[0] - 7, -1, WALL + 1, r=2.4, gap=1.2)
    # przeloty kabli: w półce (listwa → Matrix Portal) i w przegrodzie komory powietrza
    s = s - box(30, SHELF[0] - 1, 30, 52, SHELF[1] + 1, 42)
    s = s - box(AIR_X[0] - 1, SHELF[0] - 9, 30, AIR_X[0] + 3, SHELF[0] - 1, 42)
    # prowadnice płytek stojących za czołem (płytka 1,6 mm wsuwana od tyłu/góry, czujnikiem do przodu)
    for (cx, cy), bw in ((LD_C, 22.0),):
        for e in (cx - bw / 2, cx + bw / 2):
            sl = (e - 1.2, e + 2.6) if e < cx else (e - 2.6, e + 1.2)
            s = s + (box(e - 2.5, WALL, WALL, e + 2.5, SHELF[0], WALL + 9.5) - box(sl[0], WALL + 2, WALL + 5.2, sl[1], SHELF[0] + 1, WALL + 7.0))
    # słupki M2.5 pod płytki: z czoła (APDS9960, TSL2591 – płytka dokręcana od tyłu) i z dna (BME688, SHT40, SCD41, hub)
    for k, c in (('apds', APDS_C), ('tsl', TSL_C)):
        for lx, ly in HOLES[k]:
            x, y = front_xy(k, c, lx, ly)
            s = s + cyl('z', (x, y), WALL - 0.1, WALL + 5.3, 2.4) - cyl('z', (x, y), WALL + 0.6, WALL + 5.4, 1.05)
    for k, x0, z0 in FLAT:
        w, d = SIZES[k]
        for lx, ly in HOLES[k]:
            x, z = flat_xz(x0, z0, d, lx, ly)
            s = s + cyl('y', (x, z), WALL - 0.1, WALL + FLAT_H0, 2.4) - cyl('y', (x, z), WALL + 0.6, WALL + FLAT_H0 + 0.1, 1.05)
    # Matrix Portal: otwory na popychacze przycisków i USB-C w lewym boku; tuleje M2.5 na tylnej ściance (przykręcane do pokrywy) – tu: słupki od dołu skorupy
    mx, my, mz = MP_POS
    for by in MP_BTN_Y: s = s - cyl('x', (my + by, mz + 2.2), -1, WALL + 1, 2.1)
    s = s - box(-1, my + MP_USB_Y[0] - 0.8, mz + 0.4, WALL + 1, my + MP_USB_Y[1] + 0.8, mz + 4.6)
    # łączenie połówek: kołnierz z otworami M3 przy linii podziału (góra, dół)
    for SPLIT in SPLITS:
        for y in (H - WALL - 6, WALL + 6):
            s = s + box(SPLIT - 8, y - 4, RAILZ[1], SPLIT + 8, y + 4, D - BACK - 2)
            s = s - cyl('x', (y, (RAILZ[1] + D - BACK - 2) / 2), SPLIT - 9, SPLIT + 9, 1.6)
    # tuleje na wkręty pokrywy tylnej (M3, wkładki termo Ø4)
    for x, y in COVER_SCREWS:
            s = s + cyl('z', (x, y), RAILZ[1], D - BACK, 4.0) - cyl('z', (x, y), D - BACK - 8, D - BACK + 0.1, 2.0)
    return s

def back_cover():
    c = rbox(0, 0, 0, W, H, D + R, R) - box(-1, -1, -1, W + 1, H + 1, D - BACK) - box(-1, -1, D, W + 1, H + 1, D + R + 1)
    c = c + (box(WALL + 0.4, WALL + 0.4, D - BACK - 2, W - WALL - 0.4, H - WALL - 0.4, D - BACK) - box(WALL + 2.4, WALL + 2.4, D - BACK - 3, W - WALL - 2.4, H - WALL - 2.4, D - BACK + 0.1))
    # plaster miodu nad panelami (ciepło ucieka górą tyłu) – trzy pola
    for i in range(NP):
        x0 = X0 + i * PW + 18; c = c - hex_z(x0, x0 + PW - 36, CHIN + PW * 0.45, H - WALL - 10, D - BACK - 3, D + 1, r=4.0, gap=1.8)
    # przelot kabla zasilania (lewy dół) i otwory na wkręty
    c = c - cyl('z', (40.0, CHIN + 20), D - BACK - 4, D + 1, 5.0)
    for x, y in COVER_SCREWS:
            c = c - cyl('z', (x, y), D - BACK - 4, D + 1, 1.7)
    # słupki pod Matrix Portal (M2.5) od wewnątrz pokrywy
    mx, my, mz = MP_POS
    for hx, hy in MP_HOLES:
        c = c + cyl('z', (mx + hx, my + hy), mz + 1.6, D - BACK, 2.6) - cyl('z', (mx + hx, my + hy), mz + 1.5, D - BACK + 0.1, 1.1)
    # INA260: 2 słupki M2.5 (wkręt samogwintujący 2,5 x 6) + 2 podpórki
    for lx, ly in INA_HOLES:
        x, y = ina_world(lx, ly); c = c + cyl("z", (x, y), INA_ZB, D - BACK, 2.4) - cyl("z", (x, y), INA_ZB - 0.1, D - BACK + 0.1, 1.05)
    for lx, ly in INA_REST:
        x, y = ina_world(lx, ly); c = c + cyl("z", (x, y), INA_ZB, D - BACK, 1.6)
    return c

def split(m):
    e = (-1,) + SPLITS + (W + 1,)
    return [m ^ box(e[i], -1, -1, e[i + 1], H + 1, D + R + 1) for i in range(3)]

def plexi(): return box(X0 - 0.7, CHIN - 0.7, LIP + 0.15, W - X0 + 0.7, CHIN + PW + 0.7, LIP + PLX)
def panel(i): return box(X0 + i * PW + 0.2, CHIN + 0.2, PZ0, X0 + (i + 1) * PW - 0.2, CHIN + PW - 0.2, PZ0 + PT)
def logo_inlays():
    txt, yel, gry, _ = logo2d(); out = []
    for name, c, col in (('logo_napis', txt, (0.11, 0.11, 0.12)), ('logo_kropki_zolte', yel, (0.95, 0.70, 0.0)), ('logo_kropki_szare', gry, (0.55, 0.55, 0.57))):
        out.append((name, col, c.offset(-0.08, m3d.JoinType.Round).extrude(LOGO_DEPTH - 0.05).translate([LOGO_C[0], LOGO_C[1], 0.05])))
    return out
def button_pins():
    mx, my, mz = MP_POS; out = []
    for by in MP_BTN_Y:
        p = cyl('x', (my + by, mz + 2.2), -0.6, WALL + 0.6, 1.9) + cyl('x', (my + by, mz + 2.2), WALL + 0.6, WALL + 1.2, 3.0)
        out.append(p)
    return out
def foot():
    """Podstawka pod spód obudowy (para): zaokrąglony klocek z wycięciem dokładnie pod zaokrąglony spód korpusu."""
    f = rbox(-11, -16, -4, 11, 12, D + 6, 4.0)
    f = f - rbox(-40, 0, 0, 40, H, D + R, R).translate([0, 0, 0]) - box(-40, 0, R, 40, H, D)
    return f

if __name__ == '__main__':
    import trimesh
    S = split(shell()); C = split(back_cover()); NM = ('lewa', 'srodek', 'prawa')
    for n, m in [(f'obudowa_{NM[i]}', S[i]) for i in range(3)] + [(f'pokrywa_tylna_{NM[i]}', C[i]) for i in range(3)] + [('plexi_opal_3mm', plexi()), ('podstawka', foot())]:
        g = m.to_mesh(); tm = trimesh.Trimesh(np.asarray(g.vert_properties)[:, :3], np.asarray(g.tri_verts)); tm.export(f'v2_{n}.stl')
        b = tm.bounds; print(n, np.round(b[1] - b[0], 1), tm.is_watertight, len(tm.faces))
    for n, col, m in logo_inlays():
        g = m.to_mesh(); trimesh.Trimesh(np.asarray(g.vert_properties)[:, :3], np.asarray(g.tri_verts)).export(f'v2_{n}.stl')
    for i, p in enumerate(button_pins()):
        g = p.to_mesh(); trimesh.Trimesh(np.asarray(g.vert_properties)[:, :3], np.asarray(g.tri_verts)).export(f'v2_popychacz_{i+1}.stl')
    print('W x H x D', W, H, D)
