"""Rysunek ramy dla stolarza: PDF (A4) + DXF desek z otworami. DD_NP = 2 albo 3."""
import os, ezdxf, drewniany as o
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
from matplotlib.patches import Circle, FancyBboxPatch, Rectangle
plt.rcParams['font.family'] = 'DejaVu Sans'
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'drewno', f'{o.NP}_panele'); os.makedirs(OUT, exist_ok=True)
A, B, DZ, T = o.W + 2 * o.WO, o.H + 2 * o.WO, o.WZ[1] - o.WZ[0], o.WT
U = lambda x: o.W + o.WO - x; V = lambda z: z - o.WZ[0]; f = lambda v: f'{v:.1f}'.rstrip('0').rstrip('.').replace('.', ',')
feet = sorted(U(x) for x in o.FOOT_X); fz = [V(12.0), V(36.0)]; vents = sorted((U(b), U(a)) for a, b in o.VENT_X); vz = sorted(V(z) for z in o.VENT_Z); vr = o.VENT_W / 2
tops = sorted(U(x) for x in o.TOP_X); tz = V(o.TOP_Z); btn = sorted((y + o.WO, V(z)) for y, z in o.BTN_C)
# ---- DXF: (nazwa, dług., otwory) – oś v od przedniej krawędzi
def dxf(name, L, circ, slots, note):
    d = ezdxf.new('R2010'); d.units = 4; ms = d.modelspace()
    for n, c in (('OBRYS', 7), ('UCIOS_WEWN', 8), ('OTWORY', 1), ('POGLEBIENIA', 5), ('OPIS', 3)): d.layers.add(n, color=c)
    ms.add_lwpolyline([(0, 0), (L, 0), (L, DZ), (0, DZ)], close=True, dxfattribs={'layer': 'OBRYS'})
    for x in (T, L - T): ms.add_line((x, 0), (x, DZ), dxfattribs={'layer': 'UCIOS_WEWN'})
    for x, y, r, l in circ: ms.add_circle((x, y), r, dxfattribs={'layer': l})
    for x0, x1, y, r in slots: ms.add_lwpolyline([(x0 + r, y - r, 0), (x1 - r, y - r, 1), (x1 - r, y + r, 0), (x0 + r, y + r, 1)], format='xyb', close=True, dxfattribs={'layer': 'OTWORY'})
    ms.add_text(note, height=4, dxfattribs={'layer': 'OPIS'}).set_placement((0, DZ + 6)); assert not d.audit().errors; d.saveas(f'{OUT}/{name}.dxf')
YY = lambda v: DZ - v     # front u góry rysunku
dxf('rama_dol', A, [(u, YY(z), 2.0, 'OTWORY') for u in feet for z in fz] + [(u, YY(z), 3.5, 'POGLEBIENIA') for u in feet for z in fz], [(a, b, YY(z), vr) for a, b in vents for z in vz], 'DOL - widok od spodu, przednia krawedz u gory; poglebienie D7 x 3,5')
dxf('rama_gora', A, [(u, YY(tz), 1.0, 'OTWORY') for u in tops], [], 'GORA - widok od wewnatrz, przednia krawedz u gory; otwory D2 nieprzelotowe, gl. 9')
dxf('rama_lewa', B, [(u, v, 2.5, 'OTWORY') for u, v in btn], [], 'LEWA - widok z zewnatrz, dol deski po lewej, przednia krawedz na dole rysunku')
# ---- PDF
fig = plt.figure(figsize=(11.69, 8.27)); ax = fig.add_axes([0, 0, 1, 1]); sc = 1.0; PW_, PH = 297 * 2.45, 210 * 2.45; ax.set_xlim(0, PW_); ax.set_ylim(0, PH); ax.set_aspect('equal'); ax.axis('off')
K = dict(color='#222', lw=1.1); WD = '#f1dfc4'
def tx(x, y, s, fs=8, **k): ax.text(x, y, s, fontsize=fs, color=k.pop('color', '#222'), **k)
def dimh(x0, x1, y, s, up=1):
    ax.annotate('', (x0, y), (x1, y), arrowprops=dict(arrowstyle='<->', lw=.7, color='#456', shrinkA=0, shrinkB=0, mutation_scale=7)); tx((x0 + x1) / 2, y + 2 * up, s, 7.5, ha='center', va='bottom' if up > 0 else 'top', color='#234')
def dimv(y0, y1, x, s):
    ax.annotate('', (x, y0), (x, y1), arrowprops=dict(arrowstyle='<->', lw=.7, color='#456', shrinkA=0, shrinkB=0, mutation_scale=7)); tx(x + 3, (y0 + y1) / 2, s, 7.5, ha='left', va='center', color='#234')
def ords(us, y, lab=None, rot=90):
    lp = [us[0]]
    for u in us[1:]: lp.append(max(u, lp[-1] + (8.5 if rot else 0)))
    for u, l in zip(us, lp): ax.plot([X0 + u, X0 + u, X0 + l], [y + 8, y + 4, y], color='#456', lw=.5); tx(X0 + l, y - 2, f(u), 7, ha='center', va='top', color='#234', rotation=rot)
X0 = 45.0
tx(30, PH - 24, f'DeskDots Drewniany v1.2 – rama, wersja na {o.NP} panele', 15, weight='bold', va='center')
tx(30, PH - 39, 'wymiary w mm · wszystkie położenia otworów liczone od lewego końca deski i od PRZEDNIEJ krawędzi · deski sklejone na ucios 45° w jedną ramę', 8, va='center')
# widok z przodu (skala 0,55)
s0 = 0.55; fx, fy = 45.0, PH - 60 - B * s0
ax.add_patch(FancyBboxPatch((fx + 12 * s0, fy + 12 * s0), (A - 24) * s0, (B - 24) * s0, boxstyle=f'round,pad={12 * s0}', fc=WD, ec='#222', lw=1.1)); ax.add_patch(Rectangle((fx + T * s0, fy + T * s0), (A - 2 * T) * s0, (B - 2 * T) * s0, fc='white', **{'ec': '#222', 'lw': 1.1}))
for a_, b_ in (((3.5, 3.5), (T, T)), ((A - 3.5, 3.5), (A - T, T)), ((3.5, B - 3.5), (T, B - T)), ((A - 3.5, B - 3.5), (A - T, B - T))): ax.plot([fx + a_[0] * s0, fx + b_[0] * s0], [fy + a_[1] * s0, fy + b_[1] * s0], **K)
dimh(fx, fx + A * s0, fy - 9, f(A), -1); dimv(fy, fy + B * s0, fx + A * s0 + 8, f(B)); dimh(fx + T * s0, fx + (A - T) * s0, fy + B * s0 * .55, f'światło {f(A - 2 * T)}  (+0,5 / 0)'); ax.annotate('', (fx + 40, fy + T * s0), (fx + 40, fy + (B - T) * s0), arrowprops=dict(arrowstyle='<->', lw=.7, color='#456', shrinkA=0, shrinkB=0, mutation_scale=7)); tx(fx + 44, fy + B * s0 * .3, f'światło {f(B - 2 * T)} (+0,5 / 0)', 7.5, color='#234')
tx(fx + A * s0 / 2, fy + B * s0 * .72, 'WIDOK Z PRZODU', 8, ha='center', weight='bold')
nx = fx + A * s0 + 55
for i, l in enumerate(['Materiał: lite drewno 12 mm (dąb, jesion, orzech), suche 8–10 %', f'Deski: szerokość {f(DZ)}, grubość {f(T)}', f'  2 × {f(A)} (góra, dół), 2 × {f(B)} (boki) – długości po zewnętrznej', 'Słoje wzdłuż każdej deski', f'Rogi zewnętrzne R{f(o.WR)}, w środku kąt prosty (R maks. 2)', 'Krawędzie zewnętrzne zaokrąglić R1–1,5', 'Łączenie: ucios + klej, najlepiej z obcym piórem lub lamelką', 'Wykończenie: olejowosk, także od środka', 'Różnica przekątnych światła: maks. 0,5', 'Otwory wiercić przed sklejeniem']): tx(nx, PH - 66 - i * 12.2, '• ' + l if not l.startswith('  ') else '   ' + l, 8.2, va='center')
def board(y, L, name):
    ax.add_patch(Rectangle((X0, y), L, DZ, fc=WD, ec='#222', lw=1.1)); [ax.plot([X0 + x, X0 + x], [y, y + DZ], color='#888', lw=.7, ls='--') for x in (T, L - T)]
    tx(X0, y + DZ + 5, name, 8.6, weight='bold'); dimv(y, y + DZ, X0 + L + 8, f(DZ))
def hole(u, v, y, r, ec='#b00', **k): ax.add_patch(Circle((X0 + u, y + DZ - v), r, fc='white', ec=ec, lw=.9, **k))
y = 226.0
board(y, A, 'DÓŁ – widok od spodu (powierzchnia zewnętrzna), przednia krawędź u góry')
for u in feet:
    for z in fz: hole(u, z, y, 3.5, '#26c'); hole(u, z, y, 2.0)
for a, b in vents:
    for z in vz: ax.add_patch(FancyBboxPatch((X0 + a + vr, y + DZ - z - .01), b - a - 2 * vr, .02, boxstyle=f'round,pad={vr},rounding_size={vr}', fc='white', ec='#b00', lw=.9))
ords(sorted(feet + [e for ab in vents for e in ab]), y - 9)
tx(X0, y - 42, f'{len(feet) * 2} × otwór Ø4 na wylot z pogłębieniem Ø7 × 3,5 od spodu, {f(fz[0])} i {f(fz[1])} od przodu.   {len(vents) * len(vz)} × szczelina na wylot {f(2 * vr)} mm wzdłuż słojów (końce R{f(vr)}), osie {" / ".join(f(z) for z in vz)} od przodu.', 8)
y = 104.0
board(y, A, 'GÓRA – widok od wewnątrz, przednia krawędź u góry')
for u in tops: hole(u, tz, y, 1.6)
ords(tops, y - 9, rot=0); tx(X0, y - 24, f'{len(tops)} × otwór Ø2, NIEPRZELOTOWY, głębokość 9, od wewnątrz, {f(tz)} od przodu', 8)
y = 14.0
ax.add_patch(Rectangle((X0, y), B, DZ, fc=WD, ec='#222', lw=1.1)); [ax.plot([X0 + x, X0 + x], [y, y + DZ], color='#888', lw=.7, ls='--') for x in (T, B - T)]
bx = X0 + B + 12; tx(bx, y + DZ - 4, 'LEWA (patrząc z przodu) – widok z zewnątrz, DÓŁ deski po lewej, przednia krawędź na dole rysunku', 8.6, weight='bold')
for u, v in btn: ax.add_patch(Circle((X0 + u, y + v), 2.5, fc='white', ec='#b00', lw=.9))
tx(bx, y + DZ - 18, f'3 × otwór Ø5 na wylot: {" / ".join(f(u) for u, v in btn)} od dolnego końca, {f(btn[0][1])} od przodu', 8); tx(bx, y + DZ - 31, 'PRAWA: taka sama długość, bez otworów', 8); tx(bx, y + DZ - 44, 'Linie przerywane: wewnętrzna krawędź uciosu (12 mm od końca).  Modele 3D desek: pliki STEP.', 8)
fn = f'{OUT}/{o.NAME}_{o.VER}_rama_rysunek_{o.NP}p.pdf'; fig.savefig(fn); fig.savefig(f'/tmp/ww/rys{o.NP}.png', dpi=130); print(fn, 'dol', [f(u) for u in feet], [(f(a), f(b)) for a, b in vents], 'gora', [f(u) for u in tops], f(tz), 'przyciski', [(f(a), f(b)) for a, b in btn])
