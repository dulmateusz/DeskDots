"""Rysunki: przekrój obudowy z listwą czujników (bok) i rozkład czujników w listwie (widok z góry i z przodu)."""
import obudowa as o
from PIL import Image, ImageDraw, ImageFont

F = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
FB = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
f14, f16, f20, f24 = (ImageFont.truetype(F, s) for s in (15, 17, 21, 26))
b20 = ImageFont.truetype(FB, 22)
CASE, PANEL, LED, PCB, AIR, RAD, GES, LUX, WIRE = (58, 58, 64), (22, 22, 24), (245, 190, 40), (40, 130, 70), (70, 150, 220), (190, 90, 210), (230, 120, 40), (240, 200, 60), (120, 120, 128)

def label(d, xy, txt, to, col=(25, 25, 25), font=f16, anchor='lm'):
    d.line([xy, to], fill=(140, 140, 140), width=2); d.ellipse([to[0] - 4, to[1] - 4, to[0] + 4, to[1] + 4], fill=(140, 140, 140))
    d.text(xy, txt, fill=col, font=font, anchor=anchor)

W, Hh = 1600, 2000
img = Image.new('RGB', (W, Hh), 'white'); d = ImageDraw.Draw(img)
d.text((40, 28), 'DeskDots – obudowa w środku i listwa z czujnikami', fill=(20, 20, 20), font=f24)

# ---------- 1. przekrój z boku (środkowy panel) ----------
S = 3.6; ox, oy = 560, 110          # mm → px; (ox, oy) = przód, góra segmentu
def R(z0, y0, z1, y1, c, w=0):     # z: głębokość od przodu, y: od góry segmentu w dół
    d.rectangle([ox + z0 * S, oy + y0 * S, ox + z1 * S, oy + y1 * S], fill=c, outline=(0, 0, 0) if w else None, width=w)
d.text((40, 80), '1. Przekrój z boku – środkowy panel i listwa pod nim', fill=(20, 20, 20), font=b20)
H, D, t = o.H, o.D, 2.0
R(0, 0, D, o.WALL, CASE); R(0, H - o.WALL, D, H, CASE)                       # góra / dół ramki
R(D - o.BACK, 0, D, H, CASE)                                                 # plecy
for y in (o.WALL + 30, H / 2 + 4):                                           # wentylacja (szczeliny)
    R(D - o.BACK, y, D, y + 44, (235, 235, 235))
R(0, o.WALL, o.LIP_T, o.WALL + o.LIP_O + 1, CASE); R(0, H - o.WALL - o.LIP_O - 1, o.LIP_T, H - o.WALL, CASE)   # przednia krawędź
R(o.LIP_T, o.WALL, o.LIP_T + 1.2, H - o.WALL, LED)                           # diody
R(o.LIP_T + 1.2, o.WALL, o.LIP_T + o.PANEL_T, H - o.WALL, PANEL)             # panel
R(o.Z_RAIL, o.WALL, o.Z_RAIL + o.RAIL, o.WALL + o.RAIL, (90, 90, 98)); R(o.Z_RAIL, H - o.WALL - o.RAIL, o.Z_RAIL + o.RAIL, H - o.WALL, (90, 90, 98))
mp_z = o.LIP_T + o.PANEL_T + 0.5
R(mp_z, H / 2 - 32, mp_z + 1.6, H / 2 + 32, PCB); R(mp_z + 1.6, H / 2 - 12, mp_z + 9, H / 2 + 6, (30, 90, 50))   # Matrix Portal S3
R(D - o.BACK - 8, H - o.WALL - 8, D - o.BACK, H - o.WALL, (80, 80, 86))     # tulejka listwy
# listwa
py = H
R(0, py, D, py + t, CASE); R(0, py + o.POD_H - t, D, py + o.POD_H, CASE); R(0, py, 1.2, py + o.POD_H, CASE); R(D - t, py, D, py + o.POD_H, CASE)
R(t + 1.6, py + 6, t + 3.2, py + 6 + 17.8, GES)                               # płytka gestów (stoi)
d.line([ox + 0, oy + (py + o.POD_H / 2) * S, ox - 70, oy + (py + o.POD_H / 2) * S], fill=GES, width=3)
d.line([ox + (D - o.BACK - 4) * S, oy + (H - 8) * S, ox + (D - o.BACK - 4) * S, oy + (py + t) * S], fill=(0, 0, 0), width=3)   # śruba M3
d.line([ox + (D - 2) * S, oy + (H / 2) * S, ox + (D + 6) * S, oy + (H / 2 + 20) * S, ox + (D + 6) * S, oy + (py + 14) * S, ox + (D - 2) * S, oy + (py + 14) * S], fill=WIRE, width=3)   # kabel STEMMA QT
# opisy
lx = ox + D * S + 70
label(d, (lx, oy + 20), 'Ramka 4 mm (góra i dół)', (ox + D * S / 2, oy + 2 * S))
label(d, (lx, oy + 110), 'Panel LED 64×64 wsuwany z boku w rowek', (ox + (o.LIP_T + 8) * S, oy + 30 * S))
label(d, (lx, oy + 200), 'Listwy dociskowe za panelem', (ox + (o.Z_RAIL + 1.5) * S, oy + (o.WALL + 1.5) * S))
label(d, (lx, oy + 290), 'Matrix Portal S3 – wpięty w panel (16 mm miejsca)', (ox + (mp_z + 5) * S, oy + (H / 2) * S))
label(d, (lx, oy + 380), 'Szczeliny wentylacyjne w plecach', (ox + (D - 1) * S, oy + (o.WALL + 50) * S))
label(d, (lx, oy + 470), 'Tulejka M3 w dolnej ścianie – śruba listwy', (ox + (D - o.BACK - 4) * S, oy + (H - 4) * S))
label(d, (lx, oy + 560), 'Kabel STEMMA QT: listwa → Matrix Portal (przez otwór w plecach)', (ox + (D + 6) * S, oy + (py - 20) * S), col=(80, 80, 88))
label(d, (lx, oy + 650), 'Listwa z czujnikami – 150 × 28 mm, pod panelem', (ox + (D / 2) * S, oy + (py + o.POD_H - 1) * S))
d.text((40, oy + 20), 'PRZÓD', fill=(120, 120, 120), font=f16); d.text((40, oy + 44), '(diody →)', fill=(120, 120, 120), font=f14)
d.text((ox - 80, oy + (py + o.POD_H / 2) * S - 30), 'gesty', fill=GES, font=f14)
d.text((ox - 30, oy + (H + o.POD_H) * S + 12), f'głębokość {D:.0f} mm', fill=(90, 90, 90), font=f14)

# ---------- 2. listwa – widok z góry (bez pokrywy) i z przodu ----------
S2 = 6.2; gx, gy = 150, 1030
d.text((40, gy - 60), '2. Listwa z czujnikami – widok z góry (w środku) i z przodu', fill=(20, 20, 20), font=b20)
def G(x0, z0, x1, z1, c, out=None):
    d.rectangle([gx + x0 * S2, gy + z0 * S2, gx + x1 * S2, gy + z1 * S2], fill=c, outline=out, width=2 if out else 0)
PW = o.POD_W
G(0, 0, PW, D, (238, 238, 240), CASE)
for x in (46, 98): G(x, 0, x + 1.6, D, CASE)
G(0, 0, 46, 1.2, (200, 160, 230)); G(46, 0, PW, t, CASE)
# radar
G(5, 4, 40, 11, RAD, (0, 0, 0)); d.text((gx + 22 * S2, gy + 7.5 * S2), 'LD2410C', fill='white', font=f14, anchor='mm')
# gesty + światło (stoją przy przedniej ściance)
G(49.5, t + 1.6, 49.5 + 25.4, t + 3.2, GES); G(70.5 + 0.4, t + 4.4, 70.5 + 25.4, t + 6, LUX)
d.text((gx + 62 * S2, gy + 9 * S2), 'APDS9960\n(gesty)', fill=GES, font=f14, anchor='ma')
d.text((gx + 84 * S2, gy + 13 * S2), 'TSL2591\n(światło)', fill=(170, 130, 0), font=f14, anchor='ma')
# powietrze
G(101, 4, 126, 21.8, AIR, (0, 0, 0)); G(126.5, 16, 148, 33.8, AIR, (0, 0, 0))
d.text((gx + 113.5 * S2, gy + 13 * S2), 'BME688', fill='white', font=f14, anchor='mm'); d.text((gx + 137 * S2, gy + 25 * S2), 'SCD41', fill='white', font=f14, anchor='mm')
for i in range(9): G(103 + i * 5, -0.6, 105.2 + i * 5, 0.6, (255, 255, 255))
# hub + kabel
G(PW / 2 - 8, D - 9, PW / 2 + 8, D - 3, (90, 90, 96)); d.text((gx + PW / 2 * S2, gy + (D - 6) * S2), 'hub QT', fill='white', font=f14, anchor='mm')
d.text((gx, gy + D * S2 + 14), 'tył ↓ (kabel do Matrix Portala)', fill=(110, 110, 110), font=f14)
d.text((gx, gy - 26), 'przód ↑', fill=(110, 110, 110), font=f14)
for x0, x1, t1 in ((0, 46, 'Radar obecności\nprzez cienką ściankę 1,2 mm'), (47.6, 98, 'Gesty i światło\nokienka Ø 8 i Ø 6 mm'), (99.6, PW, 'Powietrze (temp., wilg., VOC, CO₂)\nkratki z przodu i od spodu,\noddzielone od ciepła paneli')):
    d.text((gx + (x0 + x1) / 2 * S2, gy + D * S2 + 48), t1, fill=(40, 40, 40), font=f16, anchor='ma', align='center')
# widok z przodu
fy = gy + D * S2 + 170
d.rectangle([gx, fy, gx + PW * S2, fy + o.POD_H * S2], fill=CASE)
d.ellipse([gx + (62 - 4) * S2, fy + (14 - 4) * S2, gx + (62 + 4) * S2, fy + (14 + 4) * S2], fill=(12, 12, 14))
d.ellipse([gx + (82 - 3) * S2, fy + (14 - 3) * S2, gx + (82 + 3) * S2, fy + (14 + 3) * S2], fill=(12, 12, 14))
for i in range(9): d.rectangle([gx + (103 + i * 5) * S2, fy + 6 * S2, gx + (105.2 + i * 5) * S2, fy + 22 * S2], fill=(12, 12, 14))
d.text((gx + PW * S2 + 20, fy + o.POD_H * S2 / 2), 'widok z przodu', fill=(110, 110, 110), font=f16, anchor='lm')
img.crop((0, 0, W, fy + int(o.POD_H * S2) + 40)).save('podglad_srodek.png')
print('ok')
