"""Podglądy obudowy v3.6 (rasteryzer C z tools/rast). Użycie: DD_NP=3 python3 render3c.py ../podglady"""
import math, os, sys, subprocess, numpy as np
from PIL import Image, ImageDraw, ImageFont
import obudowa3 as o, zlozenie3 as Z, stepload as SL
F = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'; FB = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
fnt = lambda s, b=False: ImageFont.truetype(FB if b else F, s)
RAST = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'tools', 'rast')   # gcc -O3 -o tools/rast tools/rast.c
def mm(m):
    g = m.to_mesh(); return np.asarray(g.vert_properties)[:, :3].astype(float), np.asarray(g.tri_verts).astype(int)
PARTS = []
for n, c, m, lab in Z.housing_parts():
    V, Fc = mm(m); PARTS.append((n, c, V, Fc, lab))
for n, st, (w, h, t, comp), M, lab in Z.BOARDS:
    if st: V, Fc = SL.mesh(SL.load(Z.DL + st), 0.12)
    else: V, Fc = mm(Z.box_board(w, h, t, comp, lab))
    V = (np.c_[V, np.ones(len(V))] @ M.T)[:, :3]
    PARTS.append((n, Z.BC.get(lab, (0.08, 0.22, 0.5)), V, Fc, 'board'))
BGI = None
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
        return np.c_[-(Q[..., 0] - cx) * k + Wp / 2, -(Q[..., 1] - cy) * k + Hp / 2, Q[..., 2]] if Q.ndim > 1 else np.array([-(Q[0] - cx) * k + Wp / 2, -(Q[1] - cy) * k + Hp / 2, Q[2]])   # x odbite: układ prawoskrętny (z przodu lewa = lewa)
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
    if BGI is not None: img[bg & ~edge] = BGI(Wp, Hp)[bg & ~edge]
    return Image.fromarray(np.clip(img, 0, 255).astype(np.uint8)), proj, fit


# ---------- kolory według funkcji ----------
YEL, ORG, BLU, PUR = (0.95, 0.72, 0.05), (0.96, 0.50, 0.12), (0.16, 0.42, 0.85), (0.55, 0.30, 0.70)
MODC = {'lewy': (0.95, 0.95, 0.93), 'srodkowy': (0.88, 0.93, 0.97), 'prawy': (0.95, 0.95, 0.93)}
def recolor(p):
    n, c, V, Fc, lab = p
    if n.startswith('modul_'): c = MODC[n.split('_')[1]]
    elif n.startswith('pokrywa_'): c = (0.80, 0.80, 0.78)
    elif n.startswith('slupek'): c = YEL
    elif n.startswith('wspornik'): c = ORG
    elif n.startswith('plexi'): c = (0.70, 0.82, 0.90)
    elif n.startswith('panel'): c = (0.10, 0.10, 0.12)
    elif n.startswith('nozka'): c = (0.30, 0.30, 0.32)
    elif n.startswith('kolek'): c = (0.85, 0.15, 0.15)
    elif n.startswith('popychacz'): c = ORG
    elif n.startswith(('listewka', 'grzebien')): c = ORG
    elif n.startswith('pianka'): c = (0.15, 0.15, 0.15)
    elif lab == 'board' and n != 'Matrix_Portal_S3':
        c = {'LD2410C_radar': PUR, 'INA228_pobor_pradu': (0.10, 0.55, 0.45), 'hub_STEMMA_QT_5x': (0.20, 0.20, 0.55)}.get(n, BLU)
    return (n, c, V, Fc, lab)
P = [recolor(p) for p in PARTS]
def bg_fn(Wp, Hp):
    y = np.linspace(0, 1, Hp)[:, None, None]; x = np.linspace(0, 1, Wp)[None, :, None]
    a = np.array([247, 246, 242]); b = np.array([233, 231, 223])
    g = a * (1 - 0.6 * y - 0.4 * x) + b * (0.6 * y + 0.4 * x)
    g = np.broadcast_to(g, (Hp, Wp, 3)).copy()
    for i in range(0, Wp, 36):       # delikatne kropki jak na tapetach
        for j in range(0, Hp, 36): g[j:j + 3, i:i + 3] = g[j:j + 3, i:i + 3] - 9
    return g.astype(np.int16)
BGI = bg_fn
def sel(f): return [p for p in P if f(p)]
def title(img, t, s=''):
    d = ImageDraw.Draw(img)
    for k, col in enumerate([(242, 184, 0), (160, 160, 160), (242, 184, 0), (160, 160, 160), (242, 184, 0), (160, 160, 160)]):
        cx, cy = 34 + (k % 3) * 14, 30 + (k // 3) * 14; d.ellipse([cx - 5, cy - 5, cx + 5, cy + 5], fill=col if (k % 3 + k // 3) % 2 == 0 else (160, 160, 160))
    d.text((84, 18), t, fill=(25, 25, 25), font=fnt(30, True))
    if s: d.text((84, 58), s, fill=(100, 100, 100), font=fnt(19))
    return img
LEG = [('moduł skrajny', MODC['lewy']), ('moduł środkowy', MODC['srodkowy']), ('słupki (wyjmowane)', YEL), ('wspornik / popychacze', ORG),
       ('plexi', (0.70, 0.82, 0.90)), ('czujniki', BLU), ('radar', PUR), ('INA228', (0.10, 0.55, 0.45)), ('pokrywy', (0.80, 0.80, 0.78)), ('kołki', (0.85, 0.15, 0.15))]
def legend(img):
    d = ImageDraw.Draw(img); Wp, Hp = img.size; x = 30; y = Hp - 44
    for n, c in LEG:
        col = tuple(int(v * 255) for v in c); d.rounded_rectangle([x, y, x + 22, y + 22], 5, fill=col, outline=(120, 120, 120))
        d.text((x + 30, y + 1), n, fill=(60, 60, 60), font=fnt(17)); x += 44 + d.textlength(n, font=fnt(17))
    return img
def explode(parts, k=1.0):
    out = []
    for n, c, V, Fc, lab in parts:
        dz = 0.0
        if n.startswith('pokrywa'): dz = 70
        elif n.startswith(('slupek', 'wspornik', 'Matrix')): dz = 40
        elif n.startswith('panel'): dz = 18
        elif n.startswith('plexi'): dz = 8
        elif lab == 'cable': continue
        if n.startswith('modul_'):
            i = list(o.MOD_NAMES).index(n.split('_')[1]); dx = (i - (len(o.MOD_NAMES) - 1) / 2) * 30
        else:
            mxs = V[:, 0].mean(); i = min(len(o.SPLITS), sum(mxs > s for s in o.SPLITS)); dx = (i - (len(o.MOD_NAMES) - 1) / 2) * 30
        out.append((n, c, V + np.array([dx, 0, dz * k]), Fc, lab))
    return out
out = sys.argv[1]; os.makedirs(out, exist_ok=True); NP = o.NP
noc = lambda p: p[4] != 'cover'
PF = [(n, (0.16, 0.16, 0.19) if n.startswith('plexi') else c, V, F_, l) for n, c, V, F_, l in P]
img, pj, _ = render(PF, -28, 18, 1800, 1050, pad=90)
def led_on(img, pj, path):
    from PIL import ImageFilter
    if not os.path.exists(path): return img
    led = Image.open(path).convert('RGB'); lw, lh = led.size
    mx_, my_ = 2.0 / (NP * PW_) * lw, 2.0 / PW_ * lh
    led = led.crop((int(mx_), int(my_), int(lw - mx_), int(lh - my_))).filter(ImageFilter.GaussianBlur(0.8)); lw, lh = led.size
    Q = [pj((o.W - o.X0 - 2, o.CHIN + o.PW - 2, o.WALL)), pj((o.X0 + 2, o.CHIN + o.PW - 2, o.WALL)), pj((o.X0 + 2, o.CHIN + 2, o.WALL)), pj((o.W - o.X0 - 2, o.CHIN + 2, o.WALL))]
    dst = [(q[0], q[1]) for q in Q]; src = [(0, 0), (lw, 0), (lw, lh), (0, lh)]
    A = []; B = []
    for (x, y), (u, v) in zip(dst, src):
        A.append([x, y, 1, 0, 0, 0, -u * x, -u * y]); B.append(u); A.append([0, 0, 0, x, y, 1, -v * x, -v * y]); B.append(v)
    co = np.linalg.solve(np.array(A, float), np.array(B, float))
    warped = led.transform(img.size, Image.PERSPECTIVE, tuple(co), Image.BICUBIC)
    mask = Image.new('L', img.size, 0); ImageDraw.Draw(mask).polygon(dst, fill=255)
    img.paste(warped, (0, 0), mask); return img
PW_ = o.PW
img = led_on(img, pj, f'/tmp/led{NP}.png'); legend(title(img, f'DeskDots v3.6 – {NP} panele', 'widok z przodu')).save(f'{out}/{NP}p_1_przod.png')
img, _, _ = render(sel(noc), 200, 18, 1800, 1050, pad=90); legend(title(img, 'Wnętrze od tyłu (bez pokryw)', 'żółte słupki, pomarańczowy wspornik Matrix Portal, listwa z czujnikami')).save(f'{out}/{NP}p_2_wnetrze.png')
img, _, _ = render(explode(P), 205, 24, 1800, 1050, pad=90); legend(title(img, 'Widok rozłożony', 'moduły, plexi, panele, słupki, wspornik, pokrywy')).save(f'{out}/{NP}p_7_rozlozony.png')
if NP == 3:
    img, pj3, _ = render(P, 200, 15, 1800, 1050, pad=90)
    try:
        st = Image.open(f'/home/claude/deliverables/naklejka/DeskDots_naklejka_{NP}p_600dpi_spad1mm.png').convert('RGB'); bw = int(st.width / 66 * 1.0)
        st = st.crop((bw, bw, st.width - bw, st.height - bw)); lw, lh = st.size
        sx, sy = o.STICKER; scx, scy = o.XB[-1] - o.PW / 2, o.CHIN + 4 + sy / 2; zz = o.D
        Q = [pj3((scx - sx / 2 + 0.3, scy + sy / 2 - 0.3, zz)), pj3((scx + sx / 2 - 0.3, scy + sy / 2 - 0.3, zz)), pj3((scx + sx / 2 - 0.3, scy - sy / 2 + 0.3, zz)), pj3((scx - sx / 2 + 0.3, scy - sy / 2 + 0.3, zz))]
        dst = [(q[0], q[1]) for q in Q]; src = [(0, 0), (lw, 0), (lw, lh), (0, lh)]; A = []; B = []
        for (x, y), (u, v) in zip(dst, src): A.append([x, y, 1, 0, 0, 0, -u * x, -u * y]); B.append(u); A.append([0, 0, 0, x, y, 1, -v * x, -v * y]); B.append(v)
        co = np.linalg.solve(np.array(A, float), np.array(B, float)); wp = st.transform(img.size, Image.PERSPECTIVE, tuple(co), Image.BICUBIC)
        mk = Image.new('L', img.size, 0); ImageDraw.Draw(mk).polygon(dst, fill=255); img.paste(wp, (0, 0), mk)
    except Exception as e: print('naklejka', e)
    legend(title(img, 'Tył – pokrywy z kropkami', 'kropki (półton) na każdym panelu, dziurki na wkręt w górnych rogach, naklejka, wycięcie na zasilanie')).save(f'{out}/{NP}p_3_tyl.png')
    L = sel(lambda p: noc(p) and p[2][:, 0].max() > o.W - 180 and p[0] != 'modul_srodkowy' and p[4] not in ('panel', 'plexi', 'foam') and not p[0].startswith(f'slupek_{o.NP}'))
    img, _, _ = render(L, 205, 30, 1600, 1100, pad=90); legend(title(img, 'Lewy moduł od tyłu', 'Matrix Portal na wsporniku z grzebieniem popychaczy, INA228, hub, radar, gesty')).save(f'{out}/{NP}p_4_lewy.png')
    Rt = sel(lambda p: noc(p) and p[0] != 'modul_srodkowy' and p[2][:, 0].min() < 175 and p[4] not in ('panel', 'plexi', 'bar', 'foam') and p[2][:, 1].min() < o.CHIN + 2)
    img, _, _ = render(Rt, 160, 35, 1600, 1100, pad=90); legend(title(img, 'Prawy moduł – komora powietrza', 'SCD41, BME688, SHT45 w rowkach + listewka blokująca; kropki w dnie i w boku')).save(f'{out}/{NP}p_5_komora.png')
print('ok')
if NP == 3:
    a = math.radians(6.0); Rx = np.array([[1, 0, 0], [0, math.cos(a), -math.sin(a)], [0, math.sin(a), math.cos(a)]])
    FT = [mm(o.foot(6.0).translate([x, 0, 0])) for x in o.FOOT_X]
    PT_ = [p for p in PF if not p[0].startswith('nozka')] + [(f'nozka_pochylona_{i+1}', (0.30, 0.30, 0.32), V, Fc, 'foot') for i, (V, Fc) in enumerate(FT)]
    PT_ = [(n, c, (V - np.array([0, 0, 0])) @ Rx.T, Fc, l) for n, c, V, Fc, l in PT_]
    img, pj2, _ = render(PT_, -62, 8, 1800, 1050, pad=90); title(img, 'Wariant: nóżki pochylone 6°', 'obudowa odchylona do tyłu – lepszy kąt patrzenia przy biurku; obie nóżki mają gniazda na podkładki gumowe').save(f'{out}/{NP}p_8_pochylone.png')
    print('ok2')
if NP == 3:
    # zbliżenia zmian v3.6
    near = lambda lo, hi: [p for p in P if (p[2].min(0) < hi).all() and (p[2].max(0) > lo).all()]
    S_ = [p for p in P if p[4] not in ('cable',)]
    def crop_parts(parts, lo, hi):
        out = []
        for n, c, V, Fc, l in parts:
            if not ((V.min(0) < hi).all() and (V.max(0) > lo).all()): continue
            m = ((V >= lo) & (V <= hi)).all(1)
            Fm = Fc[m[Fc].all(1)]
            if len(Fm):
                u, inv = np.unique(Fm.ravel(), return_inverse=True); out.append((n, c, V[u], inv.reshape(-1, 3), l))
        return out
    def crop_solid(names, lo, hi):               # przycięcie brył, nie siatki
        r = []
        for n, c, m, lab in Z.housing_parts():
            if not names(n): continue
            q = m ^ o.box(*lo, *hi)
            if q.volume() > 0.01: V, Fc = mm(q); r.append(next((n, p_[1], V, Fc, lab) for p_ in P if p_[0] == n))
        return r
    img, _, _ = render(crop_solid(lambda n: n.startswith(('wspornik', 'grzebien', 'popychacz', f'slupek_{NP+1}', 'wtyczka_USB')), (o.W - 100, 40, 5), (o.W + 5, 145, 60)) + [p for p in P if p[0] == 'Matrix_Portal_S3'], 205, 25, 1400, 1000, pad=110)
    title(img, 'Wspornik Matrix Portal + grzebień', 'płyta z kropkami (przewiew pod MP), grzebień na 2 wkręty, popychacze UP/DOWN wystające, RESET schowany').save(f'{out}/3p_9_wspornik.png')
    lo, hi = np.array([-2, -2, -2]), np.array([100, 40, 58])
    img, _, _ = render(crop_solid(lambda n: n.startswith(('modul', 'listewka')), lo, hi) + [p for p in P if p[4] == 'board' and p[2][:, 0].max() < hi[0] + 2], 150, 30, 1400, 1000, pad=60)
    title(img, 'Komora powietrza', 'półka podwójna, pianka uszczelniająca od tyłu, listewka na dnie, kropki w boku i w dnie').save(f'{out}/3p_10_komora.png')
    Rz = np.diag([-1.0, -1.0, 1.0])
    sel_b = [p for p in S_ if p[0] in ('modul_prawy', 'listewka_blokujaca_czujniki', 'nozka_1') or p[0].startswith(('SCD41', 'BME688', 'SHT40'))]
    sel_b = [(n, c, V @ Rz.T, Fc, l) for n, c, V, Fc, l in sel_b]
    img, _, _ = render(sel_b, 200, -55, 1400, 1000, pad=60)
    title(img, 'Spód prawego modułu (obrócony)', 'kropki w dnie – osobna wyśrodkowana siatka w każdej sekcji, 2 wkręty listewki od spodu').save(f'{out}/3p_11_spod.png')
    img, pjk, _ = render(S_, 200, 15, 2600, 1500, pad=60)
    c = pjk((o.KEY_X[0], o.KEY_Y, o.D)); cx, cy = min(max(int(c[0]), 380), 2600 - 380), min(max(int(c[1]), 260), 1500 - 260); img = img.crop((cx - 380, cy - 260, cx + 380, cy + 260))
    title(img, 'Dziurka na wkręt', 'w górnym rogu pokrywy, od środka kieszeń na łeb').save(f'{out}/3p_12_dziurka.png')
    pb = o.mp_T((0.0, o.MP_Y0 + o.MP_BTN_Y[1], o.MP_Z + 2.2))
    lo, hi = np.array([o.W - 30, pb[1] - 22, 5]), np.array([o.W + 4, pb[1] + 22, 48])
    img, _, _ = render(crop_solid(lambda n: n == 'modul_lewy' or n.startswith('popychacz'), lo, hi), 68, 12, 1400, 1000, pad=110)
    title(img, 'Przyciski Matrix Portal (lewy bok)', 'od góry: DOWN ▼, UP ▲ (główki 2 mm), RESET ○ (schowany – nie da się wcisnąć przypadkiem)').save(f'{out}/3p_13_przyciski.png')
    lo, hi = np.array([-2, -2, -2]), np.array([150, 40, 14])
    img, _, _ = render(crop_solid(lambda n: n.startswith(('modul', 'listewka')), lo, hi) + [p for p in P if p[4] == 'board' and p[2][:, 0].max() < hi[0] + 2], 165, 20, 1400, 1000, pad=60)
    title(img, 'Logo i czujnik światła od środka', 'logo z 6 otworów przy ścianie (przed SHT45), TSL2591 na 4 otworach').save(f'{out}/3p_14_logo_tsl.png')
    img, _, _ = render([p for p in S_ if p[0] == 'wspornik_matrix_portal'], 200, 25, 1400, 1000, pad=80)
    title(img, 'Wspornik Matrix Portal', 'kropki tylko w cienkiej płycie, zgrubienia z pełnego materiału, 4 otwory pod płytkę').save(f'{out}/3p_15_wspornik_sam.png')
    print('ok3')
