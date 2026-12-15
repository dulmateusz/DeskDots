"""Rysunek złożenia z opisem: widok z przodu i widok z tyłu (obudowa półprzezroczysta), numerowane opisy."""
import numpy as np, matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from mpl_toolkits.mplot3d.art3d import Poly3DCollection
from mpl_toolkits.mplot3d import proj3d
import obudowa as o
import zlozenie_pelne as Z

plt.rcParams['font.family'] = 'DejaVu Sans'
SHELL = ('segment', 'listwa', 'zaslepka', 'lacznik', 'nozka')
def mesh(m):
    g = m.to_mesh(); return np.asarray(g.vert_properties)[:, :3], np.asarray(g.tri_verts)
DATA = []
for n, c, m, lab in Z.PARTS:
    V, F = mesh(m); DATA.append((n, c, Z.tilt(V), F, lab))
for n, c, m in Z.feet():
    V, F = mesh(m); DATA.append((n, c, V, F, None))
LIGHT = np.array([0.35, 0.75, -0.55]); LIGHT /= np.linalg.norm(LIGHT)

def draw(ax, back, elev, azim):
    for n, c, V, F, lab in DATA:
        W = V[:, [0, 2, 1]]                                     # x, głębokość, wysokość
        T = W[F]; nr = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); nr /= (np.linalg.norm(nr, axis=1)[:, None] + 1e-9)
        sh = 0.45 + 0.55 * np.abs(nr @ LIGHT[[0, 2, 1]])
        shell = n.startswith(SHELL)
        alpha = (0.10 if n.startswith(('segment', 'listwa', 'zaslepka')) else 0.25) if (back and shell) else 1.0
        if back and n.startswith('panel_LED'): alpha = 0.35
        col = np.c_[np.clip(np.outer(sh, c), 0, 1), np.full(len(F), alpha)]
        pc = Poly3DCollection(T, facecolors=col, edgecolor='none'); ax.add_collection3d(pc)
    ax.set_xlim(-10, 495); ax.set_ylim(-170, 335); ax.set_zlim(-30, 230); ax.set_box_aspect((505, 505, 260))
    ax.view_init(elev, azim); ax.set_axis_off()

def pt(lab):
    for n, c, V, F, l in DATA:
        if l == lab: return V.mean(0)
def P(x, y, z):  # punkt w układzie wyświetlacza → po odchyleniu
    return Z.tilt(np.array([[x, y, z]], float))[0]

def label(fig, ax, p, num, txt, tx, ty, col='#222'):
    x, y, _ = proj3d.proj_transform(p[0], p[2], p[1], ax.get_proj())
    X, Y = fig.transFigure.inverted().transform(ax.transData.transform((x, y)))
    fig.add_artist(matplotlib.lines.Line2D([X, tx], [Y, ty], color='#888', lw=1, transform=fig.transFigure))
    fig.add_artist(matplotlib.patches.Circle((X, Y), 0.0035, color='#555', transform=fig.transFigure))
    fig.text(tx, ty, f' {num} ', fontsize=10, weight='bold', color='white', ha='center', va='center', bbox=dict(boxstyle='circle,pad=0.25', fc='#d9a400', ec='none'))
    fig.text(tx + (0.014 if tx > X else -0.014), ty, txt, fontsize=9.5, color=col, ha='left' if tx > X else 'right', va='center')

PX = Z.PX
fig = plt.figure(figsize=(16, 19), dpi=110)
fig.text(0.03, 0.975, 'DeskDots – złożenie: co gdzie jest zamontowane', fontsize=20, weight='bold')
fig.text(0.03, 0.958, '3 panele LED 64×64 P2.5 · Matrix Portal S3 · listwa z czujnikami pod środkowym panelem · wymiary płytek przybliżone', fontsize=11, color='#555')
# widok z przodu
ax = fig.add_axes([0.08, 0.56, 0.84, 0.39], projection='3d'); draw(ax, False, 14, -72)
fig.text(0.03, 0.935, 'A. Z przodu', fontsize=14, weight='bold')
yc = -o.POD_H / 2
label(fig, ax, P(o.TW * 0.5, o.H * 0.7, 0), 1, 'Panel LED 64×64 (×3) – wsuwany z boku w rowek segmentu', 0.12, 0.905)
label(fig, ax, P(PX + o.LD_X + 11, yc, 0), 2, 'Radar obecności LD2410C – za ścianką 1,2 mm, bez otworu', 0.08, 0.62)
label(fig, ax, P(PX + o.APDS_X + 12.7, yc, 0), 3, 'Okienko Ø8 – czujnik gestów APDS9960', 0.30, 0.585)
label(fig, ax, P(PX + o.TSL_X + 12.7, yc, 0), 4, 'Okienko Ø6 – czujnik światła TSL2591', 0.55, 0.585)
label(fig, ax, P(PX + 118, yc, 0), 5, 'Kratki – komora powietrza (BME688 + SCD41)', 0.70, 0.62)
label(fig, ax, P(45, -10, 30), 6, 'Wysoka nóżka (×2) – odchylenie 10°', 0.07, 0.70)
label(fig, ax, P(o.TW, o.H * 0.9, o.D), 7, 'Łącznik segmentów (×2), z tyłu', 0.62, 0.905)
# widok z tyłu
ax2 = fig.add_axes([0.08, 0.10, 0.84, 0.44], projection='3d'); draw(ax2, True, 22, 118)
fig.text(0.03, 0.53, 'B. Z tyłu – obudowa przezroczysta', fontsize=14, weight='bold')
label(fig, ax2, pt('mp'), 8, 'Matrix Portal S3 – wpięty w wejście HUB75 lewego panelu (patrząc z przodu)', 0.50, 0.505)
label(fig, ax2, pt('ribbon'), 9, 'Taśmy HUB75: panel lewy → środkowy → prawy', 0.13, 0.49)
label(fig, ax2, pt('hub'), 10, 'Hub STEMMA QT 5× – z tyłu środkowej komory listwy', 0.10, 0.20)
label(fig, ax2, pt('apds'), 11, 'APDS9960 – stoi w prowadnicach za okienkiem Ø8', 0.10, 0.165)
label(fig, ax2, pt('tsl'), 12, 'TSL2591 – stoi w prowadnicach za okienkiem Ø6', 0.10, 0.13)
label(fig, ax2, pt('ld'), 13, 'LD2410C – stoi za cienką przednią ścianką', 0.80, 0.13)
label(fig, ax2, pt('bme'), 14, 'BME688 – leży na kołkach, komora z kratkami', 0.78, 0.25)
label(fig, ax2, pt('scd'), 15, 'SCD41 (CO₂) – obok BME688, połączony łańcuchem', 0.78, 0.215)
label(fig, ax2, P(*Z.QT_OUT[3]), 16, 'Kabel STEMMA QT: hub → otwór w plecach → Matrix Portal', 0.62, 0.40, '#1f5fd6')
label(fig, ax2, P(*np.array(Z.QT_OUT[2]) - [4, 0, 0]), 17, 'Przewody radaru (5V, GND, TX, RX) – osobno do pinów Matrix Portala', 0.30, 0.32, '#c62828')
fig.text(0.03, 0.075, 'Kolejność montażu', fontsize=13, weight='bold')
steps = ['1. Wsuń panele w segmenty, połącz segmenty łącznikami i dokręć zaślepki.',
         '2. Wepnij Matrix Portal S3 w wejście HUB75 lewego panelu; taśmami HUB75 połącz lewy → środkowy → prawy (wyjście → wejście). Zasilanie 5 V paneli przewodami z zestawu.',
         '3. W listwie: radar, APDS9960 i TSL2591 wsuń od góry w prowadnice (strona z czujnikiem do przodu); BME688, SCD41 i hub przykręć do kołków M2.5.',
         '4. Kable STEMMA QT: APDS9960, TSL2591 i BME688 do huba, SCD41 łańcuchem do BME688; z huba jeden kabel ~30 cm przez tył listwy i otwór w plecach środkowego segmentu do Matrix Portala.',
         '5. Radar: 4 przewody przez wycięcia w ściankach i ten sam otwór do pinów Matrix Portala (5V, GND, TX→RX, RX→TX). Listwę przykręć 2 śrubami M3 do tulejek w dolnej ścianie segmentu.']
for i, t in enumerate(steps): fig.text(0.035, 0.055 - i * 0.012, t, fontsize=9.5, color='#333')
fig.savefig('podglad_opis.png', facecolor='white'); print('ok')
