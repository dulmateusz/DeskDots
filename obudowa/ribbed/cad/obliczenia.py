"""Kontrola funkcjonalna: stateczność, miejsce na taśmę Matrix Portala, łby wkrętów, skok przycisków, luz panel–plexi."""
import math, numpy as np, trimesh
import csg as m3d, ryflowany as o, zlozenie_r as Z, stepload as SL
def cg(m):
    g = m.to_mesh(); t = trimesh.Trimesh(np.asarray(g.vert_properties)[:, :3], np.asarray(g.tri_verts)); return np.array(t.center_mass), t.volume
M = []; P = Z.housing_parts()
for n, c, m, lab in P:
    if lab in ('cable', 'foam'): continue
    r, v = cg(m); d = {'plexi': 1.19e-3, 'panel': 250.0 / v}.get(lab, 1.27e-3 * (1.0 if lab in ('btn', 'dowel', 'mpb') else 0.72)); M.append((r, v * d))
M.append((np.array([o.W - 60, 90.0, 36.0]), 90.0))                      # elektronika i przewody
G = sum(m for r, m in M); C = sum(r * m for r, m in M) / G; h = C[1] + o.BASE_H + 0.8
print(f'{o.NP} panele: masa ok. {G:.0f} g, środek ciężkości z = {C[2]:.1f} mm, h = {h:.0f} mm nad stołem')
for nm, a in (('przód', C[2] - o.PAD_Z[0] + 6.5), ('tył', o.PAD_Z[1] + 6.5 - C[2])): print(f'  kąt przewrócenia w {nm}: {math.degrees(math.atan(a / h)):.1f}°, siła u góry {G * 9.81e-3 * a / (o.H + 8.8):.2f} N')
V, F = SL.mesh(SL.load(Z.DL + '5778_Matrix_Portal_S3.step'), 0.3); print('Matrix Portal: najwyższy element', round(o.MP_Z + V[:, 2].max(), 1), '-> do pokrywy', round(o.D - o.BACK - o.MP_Z - V[:, 2].max(), 1), 'mm (v3.5:', round(o.D - o.BACK - (6.6 + 13 + 12) - V[:, 2].max(), 1), 'mm)')
# łby wkrętów M3 (Ø5,6 × 3) – czy mają miejsce
A = {n: m for n, c, m, lab in P if lab != 'cable'}
heads = [('podstawa', o.cyl('y', (x, z), o.WALL + 1.65, o.WALL + 4.65, 2.8)) for x in o.FOOT_X for z in (12.0, 36.0)]
for k, xb in enumerate(o.XB):
    for dx in (-7.0, 7.0):
        x = xb + dx
        if o.WALL + 6.5 < x < o.W - o.WALL - 6.5: heads += [('zaczep', o.cyl('z', (x, y), o.TAB_Z[1] + 0.05, o.TAB_Z[1] + 3.05, 2.8)) for y in ((o.TOPB_YC,) if k in (0, o.NP) else (o.TOPB_YC, o.CHB_YC))]
for k in (0, o.NP): e = o.end_hole(k); heads.append(('skrajny', o.cyl('z', e, o.TAB_Z[1] - 0.55, o.TAB_Z[1] + 2.4, 2.8)))
bad = [(n, round(h_.bounding_box()[0]), a, round((h_ ^ m).volume(), 1)) for n, h_ in heads for a, m in A.items() if (h_ ^ m).volume() > 0.3]
print('łby wkrętów:', len(heads), 'kolizje:', bad)
pins = o.button_pins(); S = o.shell()
for k, p in zip(o.MP_BTN, pins):
    q = p.translate([-0.6, 0, 0]); print('  przycisk', k, 'wystaje poza ryfle', round(p.bounding_box()[3] - (o.W + o.RIB_H), 1), 'mm; po wciśnięciu 0,6 mm kolizja', round((q ^ S).volume(), 2))
print('plexi–panel:', o.PZ0 + o.TAPE, 'mm; taśma VHB', round(sum((a - x) * (b - y) for x, y, a, b in o.TAPES) / 100), 'cm²')
print('szczeliny z boku przy komorze', len(o.SLOT_AIR) * 4 * 16, 'mm² + dno', round(sum(math.pi * r * r for *_, r in o.chamber_floor_dots())), 'mm²')
