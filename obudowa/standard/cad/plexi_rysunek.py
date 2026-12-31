"""Plexi do v3.7: DXF do cięcia i rysunek PDF z wymiarami → ../plexi. Użycie: DD_NP=3 python3 plexi_rysunek.py"""
import os, math, ezdxf, obudowa3 as o
import matplotlib; matplotlib.use('Agg'); matplotlib.rcParams['font.family'] = 'DejaVu Sans'
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch
b = o.plexi().bounding_box(); w, h, r = round(b[3] - b[0], 2), round(b[4] - b[1], 2), 2.5; f = lambda v: f'{v:g}'.replace('.', ',')
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'plexi'); os.makedirs(out, exist_ok=True); nm = f'{out}/DeskDots_Standard_plexi_{o.NP}p'
d = ezdxf.new('R2010'); d.units = 4; d.layers.add('CIECIE', color=1); t = math.tan(math.pi / 8)
d.modelspace().add_lwpolyline([(r, 0, 0), (w - r, 0, t), (w, r, 0), (w, h - r, t), (w - r, h, 0), (r, h, t), (0, h - r, 0), (0, r, t)], format='xyb', close=True, dxfattribs={'layer': 'CIECIE'}); assert not d.audit().errors; d.saveas(nm + '.dxf')
from matplotlib.patches import Rectangle
fig = plt.figure(figsize=(11.69, 8.27)); ax = fig.add_axes([0, 0, 1, 1]); ax.set_xlim(0, 297); ax.set_ylim(0, 210); ax.axis('off'); C = '#3d4a57'
T = lambda x, y, s, z=10, **k: ax.text(x, y, s, fontsize=z, color='#222', **k)
T(18, 193, f'DeskDots Standard v3.7 – plexi frontowa, {o.NP} panele', 17, weight='bold'); T(18, 185.5, 'Jedna płyta PMMA 3 mm bez otworów, cięcie laserem. Wymiary w mm. Obrys 1:1 jest w pliku DXF.', 10.5)
k = min(215 / w, 74 / h); X, Y, Wd, Hd = 30, 101, w * k, h * k
ax.add_patch(FancyBboxPatch((X + r * k, Y + r * k), Wd - 2 * r * k, Hd - 2 * r * k, boxstyle=f'round,pad={r * k}', fc='#e4e9ed', ec='#222', lw=1.4))
ar = dict(arrowstyle='<->', color=C, lw=1, shrinkA=0, shrinkB=0)
ax.annotate('', (X, Y - 8), (X + Wd, Y - 8), arrowprops=ar); T(X + Wd / 2, Y - 14.5, f(w), 14, ha='center', weight='bold')
ax.annotate('', (X + Wd + 8, Y), (X + Wd + 8, Y + Hd), arrowprops=ar); T(X + Wd + 14, Y + Hd / 2, f(h), 14, va='center', ha='center', rotation=90, weight='bold')
for x in (X, X + Wd): ax.plot([x, x], [Y - 11, Y - 1], color=C, lw=.6)
for y in (Y, Y + Hd): ax.plot([X + Wd + 1, X + Wd + 11], [y, y], color=C, lw=.6)
ax.annotate(f'4 × R {f(r)}', (X + r * k * .3, Y + Hd - r * k * .3), (X + 10, Y + Hd - 11), fontsize=11, color='#222', arrowprops=dict(arrowstyle='-', color=C, lw=.8))
T(18, 76, 'Zamówienie', 12.5, weight='bold')
for i, row in enumerate([('Sztuk', 'Kolor', 'Wymiar', 'Grubość'), ('1', 'przyciemniana (dymiona), przezroczysta', f'{f(w)} × {f(h)}', '3'), ('1', 'mleczna (opal)', f'{f(w)} × {f(h)}', '3')]):
    y = 68 - i * 7.5
    for x, c in zip((18, 32, 114, 148), row): T(x, y, c, 10.5, weight='bold' if i == 0 else 'normal')
    ax.plot([18, 168], [y - 2.6] * 2, color='#c9d0d6', lw=.7)
for i, s in enumerate(['Wymiary: +0 / −0,5 mm. Płyta nie może być większa niż na rysunku.', 'Grubość rzeczywista: najwyżej 3,2 mm. Grubsza płyta wystawałaby z obudowy.', f'Rogi zaokrąglone R {f(r)}. Rogi 90° nie wejdą w gniazdo.', 'Krawędzie prosto z lasera, bez fazy. Folia ochronna z obu stron.']): T(18, 43 - i * 6.8, '• ' + s, 10)
# przekrój krawędzi z modelu, skala 4:1
q = 4.0; ox, oy = 196, 20; B = lambda x, y, a, b, c, **kw: ax.add_patch(Rectangle((ox + x * q, oy + y * q), a * q, b * q, fc=c, ec='#222', lw=.7, **kw))
T(190, 76, 'Przekrój krawędzi (4:1)', 12.5, weight='bold'); e = o.PM; z = lambda v: 9.2 - v      # przód u góry
B(0, z(o.RIM), 4, o.RIM, '#f3f2ec'); B(4, z(o.RIM), e - 0.3, o.RIM - o.PZ1, '#f3f2ec'); ax.plot([ox + 4 * q] * 2, [oy + z(o.RIM) * q + .3, oy + z(o.PZ1) * q - .3], color='#f3f2ec', lw=1.6)
B(4 + o.PG, z(o.PLX), 15, o.PLX, '#b9c7d2'); B(4 + o.PG + .2, z(o.PZ1), 3.8, o.TAPE, '#222'); B(4 + e + .2, z(9.2), 10.3, 9.2 - o.PZ0, '#4b545d')
for x, y, s, xx, yy in ((2, z(1.2), 'obudowa', -2, 11.6), (11, z(1.5), 'plexi 3', 8.2, 11.6), (7, z(3.25), 'taśma VHB 0,5 × 4', -2, 1.1), (15, z(6.5), 'panel LED', 17.5, 11.6)):
    ax.annotate(s, (ox + x * q, oy + y * q), (ox + xx * q, oy + yy * q), fontsize=9.5, color='#222', arrowprops=dict(arrowstyle='-', color=C, lw=.7))
T(18, 11, f'Gniazdo w obudowie: {f(w + 2 * o.PG)} × {f(h + 2 * o.PG)} mm, głębokość {f(o.PZ1)} mm, luz {f(o.PG)} mm z każdej strony.', 9)
T(279, 11, 'DeskDots Standard v3.7 · sprawdzone 30.12.2026', 8, ha='right'); fig.savefig(nm + '.pdf'); fig.savefig(f'/tmp/plexi{o.NP}.png', dpi=110); print(w, h, r)
