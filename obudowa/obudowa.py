"""DeskDots by mowmimejt - obudowa modulowa na 1/2/3 panele P2.5 64x64 (160,3 mm).
Uruchom: python3 obudowa.py  ->  pliki STL w tym folderze.
Wymiary w mm. Najwazniejsze: zmierz grubosc panelu (PANEL_T) i popraw przed drukiem."""
import math, manifold3d as m3d, numpy as np, trimesh

# ---------- parametry ----------
PANEL = 160.3      # bok panelu P2.5
PANEL_T = 14.0     # grubosc panelu od czola diod do tylu obudowy panelu (ZMIERZ!)
CLR = 0.4          # luz na wsuniecie panelu
LIP_T = 1.2        # grubosc przedniej krawedzi
LIP_O = 0.6        # ile krawedz zachodzi na panel
DIFF = 0.0         # grubosc dyfuzora/plexi przed panelem (0 = bez)
WALL = 4.0         # gorna/dolna ramka (cienka)
REAR = 16.0        # miejsce na Matrix Portal i kable za panelem (zasilacz na zewnatrz)
BACK = 2.5         # grubosc plecow
RAIL = 3.0         # listwa dociskowa za panelem
INS_R = 2.1        # otwor pod wtopiona tulejke M3 (4,2 mm)
SCR_R = 1.7        # przelotowy M3
TILT = 10.0        # odchylenie do tylu na nozkach [st.]

TW = PANEL + 0.3                     # szerokosc segmentu
PH = PANEL + CLR                     # wysokosc kieszeni
H = PH + 2 * WALL
GROOVE = PANEL_T + DIFF + CLR
Z_RAIL = LIP_T + GROOVE
D = Z_RAIL + RAIL + REAR + BACK      # glebokosc
POD_Z = D - BACK - 6                 # glebokosc tulejek listwy (za Matrix Portalem, przy plecach)
BOSS_Y = [WALL + 20, H - WALL - 20]
EDGE_X = 8.0
# ---------- listwa z czujnikami (pod srodkowym panelem) ----------
POD_W, POD_H = 150.0, 28.0           # szerokosc i wysokosc listwy
POD_X = [TW / 2 - 55, TW / 2 + 55]   # tulejki M3 w dolnej scianie segmentu (mocowanie listwy)

def box(x0, y0, z0, x1, y1, z1):
    return m3d.Manifold.cube([x1 - x0, y1 - y0, z1 - z0]).translate([x0, y0, z0])
def cyl_z(x, y, z0, z1, r):
    return m3d.Manifold.cylinder(z1 - z0, r, r, 48).translate([x, y, z0])
def cyl_y(x, z, y0, y1, r):
    c = m3d.Manifold.cylinder(y1 - y0, r, r, 48)  # wzdluz z
    return c.rotate([-90, 0, 0]).translate([x, y0, z])
def union(parts):
    out = parts[0]
    for p in parts[1:]: out = out + p
    return out

def segment():
    s = box(0, 0, 0, TW, H, D)
    s = s - box(-1, WALL, LIP_T, TW + 1, H - WALL, D - BACK)           # kieszen + przestrzen tylna
    s = s - box(-1, WALL + LIP_O, -1, TW + 1, H - WALL - LIP_O, LIP_T + 0.01)  # okno z przodu
    # listwy dociskowe za panelem (rowek dla panelu)
    s = s + box(0, WALL, Z_RAIL, TW, WALL + RAIL, Z_RAIL + RAIL)
    s = s + box(0, H - WALL - RAIL, Z_RAIL, TW, H - WALL, Z_RAIL + RAIL)
    # tulejki w rogach (laczniki / zaslepki)
    for x in (EDGE_X, TW - EDGE_X):
        for y in BOSS_Y:
            s = s + cyl_z(x, y, D - BACK - 9, D, 4.2)
            s = s - cyl_z(x, y, D - 7, D + 1, INS_R)
    # wentylacja w plecach
    for i in range(7):
        x = 26 + i * 18
        for y0 in (WALL + 30, H / 2 + 4):
            s = s - box(x, y0, D - BACK - 1, x + 5, y0 + 44, D + 1)
    # otwor na kable (dol, srodek)
    s = s - cyl_z(TW / 2, WALL + 14, D - BACK - 1, D + 1, 8)
    # 2 tulejki w dolnej scianie (od spodu) – mocowanie listwy z czujnikami; nieuzywane nie przeszkadzaja
    for x in POD_X:
        s = s + cyl_y(x, POD_Z, 0, WALL + 8, 4.0)
        s = s - cyl_y(x, POD_Z, -1, WALL + 6, INS_R)
    return s

def joiner():
    j = box(0, 0, 0, 2 * 16, H, 3)
    for x in (EDGE_X, 32 - EDGE_X):
        for y in BOSS_Y:
            j = j - cyl_z(x, y, -1, 4, SCR_R)
    return j

def endcap(right=False):
    c = box(-2.5, 0, 0, 0, H, D + 3)                      # bok
    c = c + box(0, WALL + LIP_O, 0, LIP_O + 0.0001, H - WALL - LIP_O, LIP_T)  # mala krawedz z przodu
    c = c + box(0, 0, D, 16, H, D + 3)                     # pas na plecach
    for y in BOSS_Y:
        c = c - cyl_z(EDGE_X, y, D - 1, D + 4, SCR_R)
    if right:
        c = c.mirror([1, 0, 0])
    return c

def foot(extra=0.0):
    """Podstawka bez srub: wyswietlacz wstawia sie w szczeline odchylona o TILT stopni.
    extra = POD_H: wysoka podstawka pod panele obok listwy z czujnikami (listwa wisi wtedy 5 mm nad blatem)."""
    L, Wd, Hh, slot_d = 64.0, 18.0, 16.0 + extra, 11.0
    f = box(0, 0, 0, Wd, 4, L)                                     # stopka
    f = f + box(0, 0, 10, Wd, Hh, L - 10)                          # blok
    sl = box(-1, -50, -(D + 0.6) / 2, Wd + 1, 60, (D + 0.6) / 2)   # szczelina na grubosc obudowy
    sl = sl.rotate([-TILT, 0, 0]).translate([0, Hh - slot_d, L / 2 + 2])
    f = f - (sl - box(-2, -100, -100, Wd + 2, Hh - slot_d, 200))
    return f.translate([-Wd / 2, 0, 0])


# uklad listwy (wspolrzedne listwy: x od lewej krawedzi, z od czola) – uzywany tez przez zlozenie STEP i rysunki
PT = 2.0                                  # scianki listwy
DV = (30.0, 88.0)                         # scianki dzialowe (grubosc 1,6)
BRD = (25.4, 17.8, 1.6)                   # plytki Adafruit STEMMA QT 1" x 0,7"
LD_X = 5.0                                # radar LD2410C 22 x 16 mm, stoi za cienka scianka
APDS_X, TSL_X = 33.6, 61.0                # plytki gestow i swiatla stoja w prowadnicach za okienkami
STAND_Z = PT + 1.4                        # przod plytek stojacych (od czola listwy)
BME_X, SCD_X, AIR_Z = 91.5, 120.0, 7.0    # plytki powietrza leza na kolkach w komorze powietrza
HUB_X, HUB_Z = 48.0, 13.0                 # hub STEMMA QT 5x lezy z tylu srodkowej komory
def pod():
    """Listwa z czujnikami pod wyswietlaczem: x od 0 do POD_W, y od -POD_H do 0 (gora przylega do spodu segmentu), z od 0 (przod) do D.
    Komory od lewej: radar LD2410C (za cienka scianka 1,2 mm, bez otworu) | gesty APDS9960 + swiatlo TSL2591 (okienka Ø8 i Ø6, plytki stoja w prowadnicach)
    + hub STEMMA QT z tylu | powietrze BME688 + CO2 SCD41 (kratki z przodu i od spodu, z dala od ciepla paneli)."""
    t = PT; bw, bh, bt = BRD; yc = -POD_H / 2
    p = box(0, -POD_H, 0, POD_W, 0, D)
    p = p - box(t, -POD_H + t, t, POD_W - t, -t, D - t)                  # wnetrze
    p = p - box(t, -POD_H + t, -1, DV[0], -t, 0.8)                        # radar: przod tylko 1,2 mm (fale przechodza)
    for x in DV:                                                          # scianki dzialowe z wycieciem na kable u gory z tylu
        p = p + (box(x, -POD_H, 0, x + 1.6, 0, D) - box(x - 1, -t - 7, D - t - 12, x + 3, -t + 0.1, D - t + 0.1))
    # okienka: gesty (APDS9960) i swiatlo (TSL2591) na srodku plytek
    p = p - cyl_z(APDS_X + bw / 2, yc, -1, t + 1, 4.0)
    p = p - cyl_z(TSL_X + bw / 2, yc, -1, t + 1, 3.0)
    # prowadnice: przy kazdej krawedzi plytki klocek z rowkiem na plytke 1,6 mm (wsuwana od gory)
    for x0, w in ((LD_X, 22.0), (APDS_X, bw), (TSL_X, bw)):
        for e in (x0, x0 + w):
            g = box(e - 1.8, -POD_H + t, t + 0.4, e + 1.8, -t, t + 4.4) - box(e - 1.9, -POD_H + t + 2, STAND_Z - 0.2, e + 1.9, -t + 0.1, STAND_Z + bt + 0.2)
            p = p + g
    # komora powietrza: kratki z przodu i od spodu
    for i in range(11):
        x = DV[1] + 5 + i * 5
        p = p - box(x, -POD_H + 6, -1, x + 2.2, -6, t + 1)
        p = p - box(x, -POD_H - 1, 6, x + 2.2, -POD_H + t + 1, D - 8)
    # kolki dystansowe M2.5 pod plytki lezace (otwory 2,54 mm od rogow)
    for x0, z0 in ((BME_X, AIR_Z), (SCD_X, AIR_Z), (HUB_X, HUB_Z)):
        for cx, cz in ((x0 + 2.54, z0 + 2.54), (x0 + bw - 2.54, z0 + 2.54), (x0 + 2.54, z0 + bh - 2.54), (x0 + bw - 2.54, z0 + bh - 2.54)):
            p = p + cyl_y(cx, cz, -POD_H + t, -POD_H + t + 3, 2.2)
            p = p - cyl_y(cx, cz, -POD_H + t, -POD_H + t + 3.1, 1.1)
    # otwor na kable w plecach listwy (do Matrix Portala przez otwor w plecach segmentu)
    p = p - box(POD_W / 2 - 6, -POD_H + 8, D - t - 1, POD_W / 2 + 6, -t - 4, D + 1)
    # sruby M3 od srodka listwy w gore, do tulejek w dolnej scianie segmentu; od spodu otwory na wkretak
    for x in POD_X:
        xl = x - (TW - POD_W) / 2
        p = p - cyl_y(xl, POD_Z, -t - 1, 1, SCR_R)
        p = p - cyl_y(xl, POD_Z, -POD_H - 1, -POD_H + t + 1, 3.5)
    return p

def save(m, name):
    mesh = m.to_mesh()
    tm = trimesh.Trimesh(np.array(mesh.vert_properties)[:, :3], np.array(mesh.tri_verts))
    tm.export(name)
    b = tm.bounds; return name, np.round(b[1] - b[0], 1), tm.is_watertight

if __name__ == '__main__':
    for m, n in [(segment(), 'segment_panel.stl'), (joiner(), 'lacznik.stl'), (endcap(), 'zaslepka_lewa.stl'),
                 (endcap(True), 'zaslepka_prawa.stl'), (foot(), 'nozka.stl'), (foot(POD_H), 'nozka_wysoka.stl'), (pod(), 'listwa_czujnikow.stl')]:
        print(save(m, n))
    print('H', round(H, 1), 'D', round(D, 1), 'TW', TW)
