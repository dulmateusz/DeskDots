"""Rysunki DeskDots v2 (C z-buffer w tools/rast) + PDF z opisem montażu."""
import math, os, subprocess, numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
import obudowa2 as o, zlozenie2 as Z, stepload as SL

F = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'; FB = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
fnt = lambda s, b=False: ImageFont.truetype(FB if b else F, s)
RAST = os.path.join(os.path.dirname(__file__), 'tools', 'rast')

def mm(m):
    g = m.to_mesh(); return np.asarray(g.vert_properties)[:, :3].astype(float), np.asarray(g.tri_verts).astype(int)
PARTS = []                                        # (nazwa, kolor, V, F, etykieta)
for n, c, m, lab in Z.housing_parts():
    V, Fc = mm(m); PARTS.append((n, c, V, Fc, lab))
BCOL = {'mp': (0.12, 0.12, 0.13), 'ld': (0.55, 0.25, 0.65), 'tsl': (0.15, 0.3, 0.6)}
for n, st, (w, h, t, comp), M, lab in Z.BOARDS:
    if st: V, Fc = SL.mesh(SL.load(Z.DL + st), 0.12)
    else: V, Fc = mm(Z.box_board(w, h, t, comp, lab))
    V = (np.c_[V, np.ones(len(V))] @ M.T)[:, :3]
    PARTS.append((n, BCOL.get(lab, (0.08, 0.22, 0.5)), V, Fc, lab))
print('trójkąty:', sum(len(p[3]) for p in PARTS))

def view(az, el):
    a, e = math.radians(az), math.radians(el)
    Ry = np.array([[math.cos(a), 0, math.sin(a)], [0, 1, 0], [-math.sin(a), 0, math.cos(a)]])
    Rx = np.array([[1, 0, 0], [0, math.cos(e), -math.sin(e)], [0, math.sin(e), math.cos(e)]])
    return Rx @ Ry
def render(parts, az, el, Wp, Hp, pad=40, light=(-0.35, 0.55, -0.75), fit=None):
    R = view(az, el); C = np.array([o.W / 2, o.H / 2, o.D / 2])
    allV = np.vstack([p[2] for p in parts]); P = (allV - C) @ R.T
    if fit is None:
        sx = (P[:, 0].max() - P[:, 0].min()); sy = (P[:, 1].max() - P[:, 1].min())
        k = min((Wp - 2 * pad) / sx, (Hp - 2 * pad) / sy); cx = (P[:, 0].max() + P[:, 0].min()) / 2; cy = (P[:, 1].max() + P[:, 1].min()) / 2
        fit = (k, cx, cy)
    k, cx, cy = fit
    def proj(X):
        Q = (np.asarray(X, float) - C) @ R.T
        return np.c_[(Q[..., 0] - cx) * k + Wp / 2, -(Q[..., 1] - cy) * k + Hp / 2, Q[..., 2]] if Q.ndim > 1 else np.array([(Q[0] - cx) * k + Wp / 2, -(Q[1] - cy) * k + Hp / 2, Q[2]])
    L = np.array(light); L /= np.linalg.norm(L); T = []; Cc = []
    for n, c, V, Fc, lab in parts:
        S = proj(V); tri = S[Fc]; W3 = ((V - C) @ R.T)[Fc]
        nr = np.cross(W3[:, 1] - W3[:, 0], W3[:, 2] - W3[:, 0]); nr /= (np.linalg.norm(nr, axis=1)[:, None] + 1e-12)
        sh = 0.55 + 0.45 * np.abs(nr @ L)
        T.append(tri.reshape(-1, 9)); Cc.append(np.outer(sh, c))
    T = np.vstack(T).astype(np.float32); Cc = np.vstack(Cc).astype(np.float32)
    with open('/tmp/r_in.bin', 'wb') as f: f.write(np.int32(len(T)).tobytes()); f.write(T.tobytes()); f.write(Cc.tobytes())
    subprocess.run([RAST, str(Wp), str(Hp), '/tmp/r_in.bin', '/tmp/r_img.bin', '/tmp/r_z.bin'], check=True)
    img = np.fromfile('/tmp/r_img.bin', np.uint8).reshape(Hp, Wp, 3).astype(np.int16); Zb = np.fromfile('/tmp/r_z.bin', np.float32).reshape(Hp, Wp)
    bg = Zb > 1e29; Zf = np.where(bg, np.nan, Zb)
    dz = np.zeros_like(Zb);
    for sh_ in ((0, 1), (1, 0)):
        Z2 = np.roll(Zf, sh_, axis=(0, 1)); d = np.abs(Zf - Z2); dz = np.maximum(dz, np.nan_to_num(d, nan=50))
    edge = ((dz > 2.5 / max(k, 0.1) * 1.2) & ~bg & ~np.roll(bg, 1, 0) & ~np.roll(bg, 1, 1)) | ((bg ^ np.roll(bg, 1, 0)) | (bg ^ np.roll(bg, 1, 1)))
    img[edge] = (img[edge] * 0.45).astype(np.int16)
    return Image.fromarray(np.clip(img, 0, 255).astype(np.uint8)), proj, fit

def callout(d, p, num, text, tx, ty, col=(30, 30, 30), side=None):
    side = side or ('r' if tx > p[0] else 'l')
    d.line([tuple(p[:2]), (tx, ty)], fill=(120, 120, 120), width=2); d.ellipse([p[0] - 4, p[1] - 4, p[0] + 4, p[1] + 4], fill=(90, 90, 90))
    d.ellipse([tx - 15, ty - 15, tx + 15, ty + 15], fill=(240, 176, 0)); d.text((tx, ty), str(num), fill='white', font=fnt(16, True), anchor='mm')
    d.text((tx + 22, ty) if side == 'r' else (tx - 22, ty), text, fill=col, font=fnt(17), anchor='lm' if side == 'r' else 'rm')

def page(title, sub):
    pg = Image.new('RGB', (2480, 1754), 'white'); d = ImageDraw.Draw(pg)   # A4 poziomo @ 210 dpi
    d.text((70, 50), title, fill=(20, 20, 20), font=fnt(44, True)); d.text((72, 110), sub, fill=(110, 110, 110), font=fnt(22))
    d.text((2410, 1700), 'DeskDots by mowmimejt · obudowa v2 · ' + __import__('datetime').date.today().isoformat(), fill=(150, 150, 150), font=fnt(18), anchor='rm')
    return pg, d
def sel(fn): return [p for p in PARTS if fn(p)]
NOCOV = lambda p: p[4] != 'cover'
pages = []

# --- strona 1: widok ogólny ---
pg, d = page('DeskDots – obudowa v2', 'biały druk 3D, zaokrąglone krawędzie, mleczna plexi przed panelami, czujniki w listwie pod ekranami, wentylacja w plaster miodu')
im, P, _ = render(PARTS, -28, 16, 2300, 1180); pg.paste(im, (90, 170))
d.text((90, 1400), f'Wymiary: {o.W:.0f} × {o.H:.0f} × {o.D:.0f} mm (szer. × wys. × głęb.) · 3 panele 160 × 160 mm · podział do druku: 3 części korpusu + 3 pokrywy (największa {max(o.SPLITS[0], o.W - o.SPLITS[1]):.0f} mm)', fill=(40, 40, 40), font=fnt(24))
d.text((90, 1450), 'Kolory: korpus i pokrywy – biały (PLA/PETG); logo – wkładki: napis grafitowy, kropki żółte i szare (druk wielokolorowy albo osobne wkładki wklejane).', fill=(40, 40, 40), font=fnt(22))
d.text((90, 1495), 'Plexi: opal (mleczna) 3 mm, 481 × 161 mm – wkładana od tyłu w kieszeń ramki, jedna tafla na całą szerokość.', fill=(40, 40, 40), font=fnt(22))
pages.append(pg)

# --- strona 2: przód z opisem ---
pg, d = page('Przód – co gdzie jest', 'czujniki patrzące do przodu są w listwie pod ekranami; powietrze z boku, z dala od ciepła paneli')
im, P, fit = render(PARTS, 0, 0, 2300, 1000, pad=60); pg.paste(im, (90, 300))
off = np.array([90, 300, 0])
pt = lambda X: P(np.array(X, float)) + off
callout(d, pt((o.W / 2, o.CHIN + 120, 0)), 1, 'Mleczna plexi 3 mm – za nią 3 panele LED 64×64 (przykręcone do profili)', 1400, 230)
callout(d, pt((o.LD_C[0], o.LD_C[1], 0)), 2, 'Radar obecności LD2410C – za ścianką 1,2 mm (bez otworu)', 110, 1600, side='r')
callout(d, pt((o.APDS_C[0], o.APDS_C[1], 0)), 3, 'Okienko Ø7 – gesty APDS9960', 760, 1520)
callout(d, pt((o.LOGO_C[0], o.LOGO_C[1], 0)), 4, 'Logo DeskDots – wkładki w kolorze', 1150, 1440)
callout(d, pt((o.TSL_C[0], o.TSL_C[1], 0)), 5, 'Okienko Ø6 – światło TSL2591', 1560, 1520)
callout(d, pt((o.W - 40, 18, 0)), 6, 'Kratka (plaster miodu) – komora powietrza', 1900, 1440)
pages.append(pg)

# --- strona 3: tył bez pokryw ---
pg, d = page('Tył bez pokryw – elektronika', 'pokrywy tylne zdjęte; Matrix Portal przykręcony przy lewym boku, przyciski i USB-C dostępne z boku')
parts = sel(NOCOV); im, P, fit = render(parts, 180, 12, 2300, 1150, pad=60); pg.paste(im, (90, 200))
off = np.array([90, 200, 0]); pt = lambda X: P(np.array(X, float)) + off
def ctr(lab):
    for p in PARTS:
        if p[4] == lab: return p[2].mean(0)
mx, my, mz = o.MP_POS
callout(d, pt(ctr('mp')), 7, 'Matrix Portal S3 – 4 słupki M2.5 z pokrywy; taśma HUB75 do wejścia lewego panelu', 1500, 250)
callout(d, pt((o.X0 + 288 + 32, o.CHIN + 80, o.RAILZ[1] + 1)), 8, 'Taśmy HUB75: panel lewy → środkowy → prawy', 110, 1550, side='r')
callout(d, pt((o.W / 2, o.CHIN + o.PANEL_SCREWS[2][1], o.RAILZ[1])), 9, 'Profile: panele przykręcone śrubami M3 do tulei z tyłu panelu', 110, 1620, side='r')
callout(d, pt(ctr('hub')), 10, 'Hub STEMMA QT 5× – za logo', 1300, 1480)
callout(d, pt(ctr('scd')), 11, 'Komora powietrza: BME688, SHT40, SCD41 na kołkach', 110, 1480, side='r')
callout(d, pt((40, o.CHIN + 20, o.D)), 12, 'Przelot zasilania 5 V (w pokrywie)', 2050, 1480)
pages.append(pg)

# --- strona 4: listwa w przekroju (z góry) ---
pg, d = page('Listwa pod ekranami – widok z góry w przekroju', 'przecięte nad półką; czoło na dole rysunku')
Vc, Fcc = mm(o.shell() ^ o.box(-1, -1, -1, o.W + 1, o.SHELF[0] - 0.2, o.D + 1))
parts = [('chin', Z.WHITE, Vc, Fcc, None)] + [p for p in PARTS if p[4] in ('ld', 'apds', 'tsl', 'hub', 'bme', 'sht', 'scd', 'logo') or (p[4] == 'cable' and 'tasma' not in p[0] and 'zasil' not in p[0])]
im, P, fit = render(parts, 0, -90, 2300, 900, pad=50, light=(0.2, -0.9, -0.3)); pg.paste(im, (90, 330))
off = np.array([90, 330, 0]); pt = lambda X: P(np.array(X, float)) + off
callout(d, pt(ctr('ld')), 2, 'LD2410C – w prowadnicach, antena do przodu', 110, 1530, side='r')
callout(d, pt(ctr('apds')), 3, 'APDS9960 – w prowadnicach za okienkiem', 700, 1440)
callout(d, pt(ctr('hub')), 10, 'Hub STEMMA QT', 1150, 1350)
callout(d, pt(ctr('tsl')), 5, 'TSL2591 – w prowadnicach za okienkiem', 1500, 1440)
callout(d, pt(ctr('bme')), 13, 'BME688', 1880, 1300)
callout(d, pt(ctr('sht')), 14, 'SHT40', 2050, 1380)
callout(d, pt(ctr('scd')), 15, 'SCD41 (CO₂)', 2200, 1460)
d.text((90, 1560), 'Kable STEMMA QT (niebieskie): APDS9960, TSL2591 i łańcuch BME688 → SHT40 → SCD41 do huba; z huba jeden kabel ~30 cm przez otwór w półce do Matrix Portala.', fill=(40, 40, 40), font=fnt(22))
d.text((90, 1600), 'Radar (czerwone): 4 przewody 5V, GND, TX→RX, RX→TX do złącza Matrix Portala. Ciepło paneli nie dociera do komory powietrza (półka + przegroda).', fill=(40, 40, 40), font=fnt(22))
pages.append(pg)

# --- strona 5: boki ---
pg, d = page('Boki', 'lewy: przyciski i USB-C Matrix Portala · prawy: wlot powietrza do czujników')
im, P, fit = render(PARTS, -90, 0, 1100, 1150, pad=60); pg.paste(im, (90, 250)); offL = np.array([90, 250, 0]); PL = P
im2, P2, fit2 = render(PARTS, 90, 0, 1100, 1150, pad=60); pg.paste(im2, (1290, 250)); offR = np.array([1290, 250, 0])
callout(d, PL(np.array([0, my + o.MP_BTN_Y[1], mz + 2.2])) + offL, 16, '3 popychacze przycisków Matrix Portala (RESET, UP, DOWN)', 1150, 560)
callout(d, PL(np.array([0, my + 8.5, mz + 2.5])) + offL, 17, 'USB-C (programowanie, zasilanie płytki)', 1150, 820)
callout(d, P2(np.array([o.W, 18, 25])) + offR, 6, 'Plaster miodu – komora powietrza', 1350, 1500)
pages.append(pg)

# --- strona 6: części i montaż ---
pg, d = page('Części do druku i montaż', 'pliki STL i STEP w paczce')
rows = [('obudowa_lewa / _srodek / _prawa', 'biały', 'korpus, 3 części łączone śrubami M3 (kołnierze przy złączach paneli)'),
        ('pokrywa_tylna_lewa / _srodek / _prawa', 'biały', 'plaster miodu nad panelami, słupki pod Matrix Portal, przelot zasilania'),
        ('logo_napis, logo_kropki_zolte, logo_kropki_szare', 'grafit / żółty / szary', 'wkładki 0,75 mm w zagłębienie logo (albo druk wielokolorowy)'),
        ('popychacz_przycisku ×3', 'żółty', 'RESET, UP, DOWN – wsuwane od środka w lewy bok'),
        ('podstawka ×2', 'biały', 'wsuwana pod zaokrąglony spód, stabilne ustawienie na biurku'),
        ('plexi mleczna 3 mm', '—', '481 × 161 mm (opal 3 mm, np. cięta laserowo)')]
y = 200
for a, b, c in rows:
    d.text((90, y), a, fill=(20, 20, 20), font=fnt(24, True)); d.text((900, y), b, fill=(80, 80, 80), font=fnt(22)); d.text((1250, y), c, fill=(60, 60, 60), font=fnt(22)); y += 62
y += 30; d.text((90, y), 'Montaż', fill=(20, 20, 20), font=fnt(30, True)); y += 60
steps = ['1. Wklej wkładki logo; włóż popychacze przycisków w lewy bok; włóż plexi od tyłu w kieszeń ramki.',
         '2. Złóż 3 części korpusu (śruby M3 × 16 w kołnierzach), wtop wkładki gwintowane M3 w tuleje pokryw.',
         '3. Przykręć panele do profili (M3 × 8 w tuleje panelu – sprawdź rozstaw u siebie; panele z magnesami trzymają się na stalowych podkładkach przyklejonych do profili), połącz taśmami HUB75: lewy → środkowy → prawy.',
         '4. LD2410C wsuń w prowadnice (bez otworów); APDS9960 i TSL2591 przykręć od tyłu do słupków na czole (M2.5×6), BME688, SHT40, SCD41 i hub do słupków na dnie (M2.5×6).',
         '5. Podłącz kable STEMMA QT i radar; przeprowadź przez otwór w półce. Matrix Portal przykręć do słupków pokrywy lewej, taśmą HUB75 do wejścia lewego panelu.',
         '6. Zasilanie 5 V (≥ 4 A przy ograniczonej jasności, 10 A przy pełnej bieli) do paneli i Matrix Portala; zamknij pokrywy wkrętami M3.']
for t in steps: d.text((90, y), t, fill=(40, 40, 40), font=fnt(22)); y += 46
y += 20
for t in ['Do sprawdzenia przed drukiem: grubość i rozstaw tulei paneli (przyjęte 13 mm i otwory z zdjęcia), położenie czujnika na płytkach TSL2591 i LD2410C (modele przybliżone),',
          'wysokość elementów Matrix Portala (model Adafruit 5778). Modele Adafruit: github.com/adafruit/Adafruit_CAD_Parts (MIT).']:
    d.text((90, y), t, fill=(150, 90, 0), font=fnt(20)); y += 34
pages.append(pg)

pages[0].save('DeskDots_v2_obudowa.pdf', save_all=True, append_images=pages[1:], resolution=210)
for i, p in enumerate(pages): p.save(f'/tmp/v2_p{i+1}.png')
print('PDF ok')
