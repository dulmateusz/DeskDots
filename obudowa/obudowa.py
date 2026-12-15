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
BOSS_Y = [WALL + 20, H - WALL - 20]
EDGE_X = 8.0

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

def foot():
    """Podstawka bez srub: wyswietlacz wstawia sie w szczeline odchylona o TILT stopni."""
    L, Wd, Hh, slot_d = 64.0, 18.0, 16.0, 11.0
    f = box(0, 0, 0, Wd, 4, L)                                     # stopka
    f = f + box(0, 0, 10, Wd, Hh, L - 10)                          # blok
    sl = box(-1, -50, -(D + 0.6) / 2, Wd + 1, 60, (D + 0.6) / 2)   # szczelina na grubosc obudowy
    sl = sl.rotate([-TILT, 0, 0]).translate([0, Hh - slot_d, L / 2 + 2])
    f = f - (sl - box(-2, -100, -100, Wd + 2, Hh - slot_d, 200))
    return f.translate([-Wd / 2, 0, 0])

def save(m, name):
    mesh = m.to_mesh()
    tm = trimesh.Trimesh(np.array(mesh.vert_properties)[:, :3], np.array(mesh.tri_verts))
    tm.export(name)
    b = tm.bounds; return name, np.round(b[1] - b[0], 1), tm.is_watertight

if __name__ == '__main__':
    for m, n in [(segment(), 'segment_panel.stl'), (joiner(), 'lacznik.stl'), (endcap(), 'zaslepka_lewa.stl'),
                 (endcap(True), 'zaslepka_prawa.stl'), (foot(), 'nozka.stl')]:
        print(save(m, n))
    print('H', round(H, 1), 'D', round(D, 1), 'TW', TW)
