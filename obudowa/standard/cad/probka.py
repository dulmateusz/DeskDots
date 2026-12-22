"""DeskDots – próbka pasowań (pkt 57): mały wydruk ok. 1 h do sprawdzenia luzu FIT przed pełnym drukiem.
Płytka 84 × 40 mm (grubość ściany obudowy) z:
  okienkiem czujnika Ø7 z zaokrągleniem, 6 otworami logo, rzędem kropek,
  tulejką z otworem na wkładkę M3 (jak tulejki pokrywy), otworem przelotowym M3,
  rowkiem płytki czujnika (szczelina 1,6 mm + luz), ścianką z otworem popychacza,
  blokiem z otworem na kołek 3 mm.
Osobno: popychacz testowy (UP/DOWN) i kołek – wkłada się je w próbkę.
Drukować jak moduły: płytą do stołu. Jeśli coś za ciasno / za luźno – zmień FIT w obudowa3.py (domyślnie 0,3 mm)."""
import os, sys
import numpy as np
import obudowa3 as o
from obudowa3 import box, cyl, U, WALL, FIT

L, Wd = 84.0, 40.0
def coupon():
    import manifold3d as m3d
    p = m3d.Manifold.batch_hull([cyl('z', (x, y), 0, WALL, 3.0) for x in (3.0, L - 3.0) for y in (3.0, Wd - 3.0)])
    p = p - o.win_cut((10.0, 12.0))                                                  # okienko Ø7
    p = p - o.dots_cut([(6.0 + i * 5.6, 31.0 + j * 5.6, 1.75) for i in range(3) for j in range(-1, 1)], 'z', -1, WALL + 1)   # logo 3×2
    p = p - o.dots_cut([(26.0 + i * 4.5, 6.0, 1.5) for i in range(4)], 'z', -1, WALL + 1)                                   # kropki
    # tulejka pokrywy z otworem na wkładkę M3 (Ø4, 8 mm) + otwór przelotowy M3
    p = p + cyl('z', (32.0, 26.0), WALL - 0.1, WALL + 12.0, o.CT_R) - cyl('z', (32.0, 26.0), WALL + 4.0, WALL + 12.1, 2.0)
    p = p - cyl('z', (44.0, 26.0), -1, WALL + 1, 1.7)
    # rowek płytki czujnika (jak w komorze): dwa żeberka, szczelina 2·(0,8 + FIT/3)
    g = 0.8 + FIT / 3
    for sg in (-1, 1): p = p + box(56.0 + sg * g - (1.4 if sg < 0 else 0), 4.0, WALL - 0.1, 56.0 + sg * g + (1.4 if sg > 0 else 0), 22.0, WALL + 2.5)
    # ścianka z otworem popychacza (oś x, jak w boku obudowy)
    p = p + box(66.0, 4.0, WALL - 0.1, 66.0 + WALL, 18.0, WALL + 12.0) - cyl('x', (11.0, WALL + 7.0), 65.0, 70.0, o.PIN_R + FIT * 0.7)
    # blok z otworem na kołek 3 mm (oś x, jak w blokach łączenia modułów)
    p = p + box(66.0, 24.0, WALL - 0.1, 80.0, 36.0, WALL + 8.0) - cyl('x', (30.0, WALL + 4.0), 65.0, 81.0, 1.6)
    return p
def test_pin():
    c = (0.0, 0.0); r = o.PIN_R
    return cyl('x', c, -1.3, 8.0, r) + cyl('x', c, -2.0, -1.3, r - 0.6, 32, r) + cyl('x', c, -2.2, -2.0, r - 1.0, 32, r - 0.6) + cyl('x', c, 8.0, 8.6, 3.0)

if __name__ == '__main__':
    import trimesh
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'stl', 'probka')
    os.makedirs(out, exist_ok=True)
    for n, m in (('probka_pasowan', coupon()), ('probka_popychacz', test_pin()), ('probka_kolek', o.dowel())):
        g = m.to_mesh(); tm = trimesh.Trimesh(np.asarray(g.vert_properties)[:, :3], np.asarray(g.tri_verts)); tm.export(f'{out}/{n}.stl')
        print(n, np.round(tm.bounds[1] - tm.bounds[0], 1), tm.is_watertight, round(tm.volume * 1.24 / 1000, 1), 'g')
