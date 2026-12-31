"""Złożenie DeskDots Drewniany (DD_NP = 2 albo 3) do STEP: części z dokładnych brył (walce, łuki), panele, płytki Adafruit, przewody.
Wynik: ../step/DeskDots_Drewniany_v1.2_<NP>p_zlozenie.step oraz osobny STEP każdej części do druku w ../step/<NP>_panele/"""
import math, os, numpy as np, csg as m3d
import drewniany as o
DL = os.environ.get('DD_STEP_DIR', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'adafruit_step')) + '/'   # modele STEP płytek Adafruit (Adafruit_CAD_Parts na GitHubie)
WALL, CHIN = o.WALL, o.CHIN

def M_rot(ax, deg):
    a = math.radians(deg); c, s = math.cos(a), math.sin(a)
    R = {'x': [[1, 0, 0], [0, c, -s], [0, s, c]], 'y': [[c, 0, s], [0, 1, 0], [-s, 0, c]], 'z': [[c, -s, 0], [s, c, 0], [0, 0, 1]]}[ax]
    M = np.eye(4); M[:3, :3] = R; return M
def M_tr(x, y, z): M = np.eye(4); M[:3, 3] = [x, y, z]; return M

BOARDS = []   # (nazwa, plik STEP albo None, (w, h, t, comp), macierz, etykieta)
def front_board(name, step, k, c):
    w, h = o.SIZES[k]; BOARDS.append((name, step, (w, h, 1.6, 2.0), M_tr(c[0] + w / 2, c[1] - h / 2, WALL + (6.9 if k == 'ld' else o.FRONT_H + 1.6)) @ M_rot('y', 180), k))
front_board('LD2410C_radar', None, 'ld', o.LD_C)
front_board('APDS9960_gesty', '3595_APDS9960_Sensor.step', 'apds', o.APDS_C)
front_board('TSL2591_swiatlo', None, 'tsl', o.TSL_C)
FN = {'hub': ('hub_STEMMA_QT_5x', '5625_Stemma_5_Port_Hub.step'), 'ina': ('INA228_pobor_pradu', None),
      'bme': ('BME688_powietrze', '5046_BME688_Sensor.step'), 'sht': ('SHT40_temp_wilg', '4485_SHT40.step'), 'scd': ('SCD41_CO2', '5187_SCD-40_C02_Sensor.step')}
for k, x0, z0 in o.FLAT:
    w, d = o.SIZES[k]; M = M_tr(x0, WALL + o.FLAT_H0, z0 + d) @ M_rot('x', -90)
    if k == 'ina': M = M_tr(x0 + w, WALL + o.FLAT_H0, z0) @ np.array([[-1, 0, 0, 0], [0, 0, 1, 0], [0, 1, 0, 0], [0, 0, 0, 1.0]])      # zaciski do tyłu
    BOARDS.append((FN[k][0], FN[k][1], (w, d, 1.6, 0), M, k))
for k, (x, y0) in o.AIRB.items():   # poziomo, czujnikiem w dół: lokalne x -> z, y -> -x, z -> -y
    w, h = o.SIZES[k]; M = np.array([[0, -1, 0, x + h / 2], [0, 0, -1, y0 + o.PCB], [1, 0, 0, o.AIR_Z0], [0, 0, 0, 1.0]])
    BOARDS.append((FN[k][0], FN[k][1], (w, h, 1.6, 0), M, k))
BOARDS.append(('Matrix_Portal_S3', '5778_Matrix_Portal_S3.step', (64.6, 44.5, 1.6, 10.0), M_tr(o.W - o.MP_D, o.MP_Y0 + o.MP_H, o.MP_Z) @ M_rot('z', 180), 'mp'))

def bpt(name, lx, ly, lz):
    for n, st, sz, M, lab in BOARDS:
        if n == name: return tuple((M @ np.array([lx, ly, lz, 1.0]))[:3])
def tube(pts, r=1.0):
    out = None
    for a, b in zip(pts, pts[1:]):
        s = m3d.Manifold.batch_hull([m3d.Manifold.sphere(r, 10).translate(list(a)), m3d.Manifold.sphere(r, 10).translate(list(b))])
        out = s if out is None else out + s
    return out
def ribbon(pts, w=20.0, t=1.2):   # płaska taśma HUB75 (16 żył) – pasek w płaszczyźnie y
    out = None
    for a, b in zip(pts, pts[1:]):
        s = m3d.Manifold.batch_hull([o.box(p[0] - 0.6, p[1] - w / 2, p[2] - t / 2, p[0] + 0.6, p[1] + w / 2, p[2] + t / 2) for p in (a, b)])
        out = s if out is None else out + s
    return out
HUB = lambda dx: bpt('hub_STEMMA_QT_5x', 12.7 + dx, 9.0, 3.0)
QZ = 40.0
SH = (o.XL(60.0), CHIN - 1.0, 38.0)
BLUE, RED, BLK = (0.15, 0.45, 0.95), (0.85, 0.1, 0.1), (0.12, 0.12, 0.12)
INA = lambda lx, ly, lz: bpt('INA228_pobor_pradu', lx, ly, lz)
MPp = lambda lx, ly, lz: bpt('Matrix_Portal_S3', lx, ly, lz)
CABLES = [
    ('kabel_QT_gesty', BLUE, [bpt('APDS9960_gesty', 12.7, 17.0, -1.0), (o.APDS_C[0], 30, 14), (HUB(10)[0], 20, 34), HUB(10)]),
    ('kabel_QT_INA228', BLUE, [INA(26.5, 8.9, 3.2), (INA(29.5, 0, 0)[0], 20, 20), (INA(29.5, 0, 0)[0], 24, 34), (HUB(-10)[0], 24, 36), HUB(-10)]),
    ('kabel_QT_do_Matrix_Portal', BLUE, [HUB(0), (HUB(0)[0], 24, QZ), (SH[0], 30, QZ), (SH[0], SH[1] + 6, QZ), (SH[0], o.MP_Y0 - 4, QZ), MPp(49.0, 3.0, 3.0)]),
    ('kabel_QT_prawa_strona', BLUE, [bpt('BME688_powietrze', 25.5, 8.9, 3.1), bpt('BME688_powietrze', 31.0, 8.9, 3.1), (o.AX1 - 4, o.CAB_Y, o.D - 7.0), (o.AX1 + 4, o.CAB_Y, o.D - 7.0), (o.AX1 + 20, 7.2, 31), (HUB(-5)[0] - 15, 7.2, 31), (HUB(-5)[0], 14, 30), HUB(-5)]),
    ('kabel_QT_TSL', BLUE, [bpt('TSL2591_swiatlo', 9.5, 15.5, -1.0), (o.TSL_C[0], 30, 20), (o.TSL_C[0] + 5, 7.2, 29)]),
    ('kabel_QT_BME_SCD', BLUE, [bpt('BME688_powietrze', 0.0, 8.9, 3.1), bpt('BME688_powietrze', -6.0, 8.9, 3.1), bpt('SCD41_CO2', -6.0, 11.4, 3.1), bpt('SCD41_CO2', 0.0, 11.4, 3.1)]),
    ('kabel_QT_SHT_SCD', BLUE, [bpt('SHT40_temp_wilg', 25.5, 8.9, 3.1), bpt('SHT40_temp_wilg', 31.0, 8.9, 3.1), (o.BAF_X[0] - 3, o.CAB_Y, o.D - 7.0), (o.BAF_X[1] + 3, o.CAB_Y, o.D - 7.0), bpt('SCD41_CO2', 31.0, 11.4, 3.1), bpt('SCD41_CO2', 25.5, 11.4, 3.1)]),
    ('przewody_radaru_sygnal', (0.95, 0.65, 0.10), [bpt('LD2410C_radar', 11.0, 15.0, -9.0), (o.LD_C[0], 32, 30), (SH[0] - 2, 30, 36), (SH[0] - 2, SH[1] + 6, 36), MPp(30, -6, 14), MPp(24, -3, 18.2), MPp(24, 1.9, 18.2)]),
    ('przewod_radaru_GND', (0.55, 0.35, 0.25), [bpt('LD2410C_radar', 8.5, 15.0, -9.0), (o.LD_C[0] - 4, 32, 30), (SH[0] - 6, 30, 38), (SH[0] - 6, SH[1] + 6, 38), MPp(66, -6, 7), MPp(66, 4.3, 7), MPp(58.5, 4.3, 7)]),
    ('przewod_radaru_5V', (0.85, 0.15, 0.15), [bpt('LD2410C_radar', 13.5, 15.0, -9.0), (o.LD_C[0] - 4, 33, 32), (SH[0] - 6, 31, 40), (SH[0] - 6, SH[1] + 6, 40), MPp(69, -6, 7), MPp(69, 40, 7), MPp(58.5, 40, 7)]),
    ('zasilanie_5V_wejscie', RED, [(o.PWR_X, 4.5, o.D + 8), (o.PWR_X, 4.5, o.D - 6), INA(9.2, 21.0, 4.0)]),
    ('zasilanie_5V_do_paneli', RED, [INA(16.2, 21.0, 4.0), (SH[0] + 2, 24, 36), (SH[0] + 2, SH[1] + 6, 36), (SH[0] + 2, CHIN + 60, o.PB + 26), (o.XB[-2] + 67, CHIN + 72, o.PB + 9)]),
    ('masa_GND', BLK, [(o.PWR_X + 2, 4.5, o.D + 8), (o.PWR_X + 2, 4.5, o.D - 6), (SH[0] - 1, 26, 38), (SH[0] - 1, SH[1] + 6, 38), (SH[0] - 1, CHIN + 60, o.PB + 26), (o.XB[-2] + 67, CHIN + 78, o.PB + 9)]),
]
RY = CHIN + 80
RIBBONS = [(f'tasma_HUB75_{i}_{i+1}', [(o.XB[i + 1] - 33, RY, o.PB + 8), (o.XB[i + 1] - 20, RY, o.BAR_Z[1] + 2.5), (o.XB[i + 1] + 20, RY, o.BAR_Z[1] + 2.5), (o.XB[i + 1] + 33, RY, o.PB + 8)]) for i in range(o.NP - 1)]   # J1 → J2 sąsiednich paneli, płasko nad słupkiem

OAK = (0.72, 0.52, 0.32)
MYC = o.MP_Y0 + o.MP_H / 2; RIBBONS.append(('tasma_HUB75_Matrix_Portal_J1', [(o.W - 90.5, MYC, o.MP_Z + 17.0), (o.W - 101, MYC, o.MP_Z + 13.0), (o.W - 101, RY, o.PB + 15.0), (o.W - 58, RY, o.PB + 13.0), (o.W - 49.5, RY, o.PB + 9.0)]))
WHITE, BLACK, YEL = (0.93, 0.93, 0.92), (0.07, 0.07, 0.075), (0.95, 0.70, 0.0)
def housing_parts():
    P = []
    for n, m, q, pr in o.parts_list():
        if n in ('podstawa_160', 'slupek_laczenie', 'kolek_3mm', 'przymiar_do_klejenia_plexi', 'plexi_front') or n.startswith('rama'): continue
        lab = 'shell' if n.startswith('modul') else 'cover' if n.startswith('pokrywa') else 'bar' if n.startswith('slupek') else 'btn' if n.startswith('popychacz') else 'mpb'
        P.append((n, BLACK if lab in ('shell', 'cover', 'bar') else YEL, m, lab))
    for k in range(1, o.NP): P.append((f'slupek_laczenie_{k}', BLACK, o.bar(k), 'bar'))
    for k, x in enumerate(o.BASE_X): P.append((f'podstawa_160_{k+1}', BLACK, o.base().translate([x, 0, 0]), 'foot')); P.append((f'plaskownik_stal_30x5x130_{k+1}', (0.6, 0.6, 0.62), o.steel().translate([x, 0, 0]), 'steel'))
    for n, m in o.frame_boards().items(): P.append((n, OAK, m, 'wood'))
    P.append(('plexi_front', (0.05, 0.05, 0.055), o.plexi(), 'plexi')); P.append(('tasma_VHB', (0.02, 0.02, 0.02), o.tape(), 'foam'))
    for i in range(o.NP): P.append((f'panel_LED_64x64_{i+1}', (0.16, 0.16, 0.17), o.panel(i), 'panel'))
    for i, m in enumerate(o.air_hardware()): P.append((f'sruba_M2_5_czujnika_{i+1}', (0.75, 0.75, 0.78), m, 'screw'))
    P.append(('pianka_komory_EPDM', (0.15, 0.15, 0.15), o.chamber_foam(), 'foam'))
    for xb in o.SPLITS:
        for y in (o.TOPB_YC, o.CHB_YC): P.append((f'kolek_{int(xb)}_{int(y)}', (0.3, 0.3, 0.3), o.dowel().translate([xb, y, o.BAR_Z[0] + 2.5]), 'dowel'))
    for n, c, pts in CABLES: P.append((n, c, tube(pts, 1.0), 'cable'))
    for n, pts in RIBBONS: P.append((n, (0.62, 0.62, 0.66), ribbon(pts), 'cable'))
    for n, m in plugs(): P.append((n, (0.55, 0.62, 0.66), m, 'cable'))
    return P

def plugs():
    """wtyczki (wymiary ze zdjęć i pomiarów 30.12) – do kontroli miejsca: taśma w panelu 7 mm ponad ramkę, w Matrix Portalu 18 mm nad płytkę"""
    out = []; y = CHIN + o.PW / 2
    for i in range(o.NP):
        for j, x in ((1, o.XB[i + 1] - 33.0), (2, o.XB[i] + 33.0)): out.append((f'wtyczka_tasmy_panel_{i+1}_J{j}', o.box(x - 3.5, y - 13.5, o.PB + 0.05, x + 3.5, y + 13.5, o.PB + 7.0)))
        out.append((f'wtyczka_zasilania_panel_{i+1}', o.box(o.XB[i] + 61.0, CHIN + 68.0, o.PB + 0.05, o.XB[i] + 73.0, CHIN + 82.0, o.PB + 7.0)))
    mp = lambda a, b: o.mp_Tm(o.box(o.MP_D + a[0], o.MP_Y0 + a[1], o.MP_Z + a[2], o.MP_D + b[0], o.MP_Y0 + b[1], o.MP_Z + b[2]))
    out.append(('wtyczka_tasmy_Matrix_Portal', mp((53.6, 8.8, 12.3), (60.8, 35.8, 19.6))))
    out.append(('wtyczka_USB_C_katowa', mp((-15.0, 4.0, -1.3), (-0.2, 12.5, 6.7)) + mp((-15.0, -16.0, -1.3), (-0.2, 12.5, 6.7))))
    out.append(('goldpiny_z_wtyczkami', mp((15.3, 0.7, 1.6), (43.1, 3.2, 18.0))))
    return out

def box_board(w, h, t, comp, kind=None):
    b = o.box(0, 0, 0, w, h, t)
    if kind == 'tsl':
        for lx, ly in o.HOLES['tsl']: b = b - o.cyl('z', (lx, ly), -1, t + 1, 1.27)
        for x in (-1.2, w - 4.8): b = b + o.box(x, 5.5, t, x + 6.0, 12.3, t + 2.9)
        return b + o.box(w / 2 - 1.5, h / 2 - 1.5, t, w / 2 + 1.5, h / 2 + 1.5, t + 1.2)
    if kind == 'ld':
        return b + o.box(3, 2, t, 19, 11, t + 0.6) + o.box(11 - 6.35 - 1.27, h - 3.8, -8.5, 11 + 6.35 + 1.27, h - 1.3, 0)
    if kind == 'ina':   # INA228: wymiary z Adafruit-INA228-PCB (.brd) i pomiaru (wysokość 10,1 mm)
        for lx, ly in o.HOLES['ina']: b = b - o.cyl('z', (lx, ly), -1, t + 1, 1.25)
        b = b + o.box(w / 2 - 5.5, 12.9, t, w / 2 + 5.5, 20.3, t + 8.5) + o.box(w / 2 - 3.2, 8.5, t, w / 2 + 3.2, 12.0, t + 1.0)
        for x in (-1.2, w - 4.8): b = b + o.box(x, 5.5, t, x + 6.0, 12.3, t + 2.9)
        return b
    return b + o.box(w * 0.3, h * 0.3, t, w * 0.7, h * 0.7, t + comp)
BC = {'ld': (0.55, 0.25, 0.65), 'tsl': (0.1, 0.25, 0.55), 'ina': (0.05, 0.2, 0.55), 'mp': (0.1, 0.1, 0.1)}

if __name__ == '__main__':
    import stepload as SL
    from OCP.gp import gp_Trsf
    from OCP.BRepBuilderAPI import BRepBuilderAPI_Transform
    from OCP.TDocStd import TDocStd_Document
    from OCP.TCollection import TCollection_ExtendedString
    from OCP.XCAFDoc import XCAFDoc_DocumentTool, XCAFDoc_ColorSurf
    from OCP.XCAFApp import XCAFApp_Application
    from OCP.TDataStd import TDataStd_Name
    from OCP.Quantity import Quantity_Color, Quantity_TOC_RGB
    from OCP.TopLoc import TopLoc_Location
    from OCP.STEPCAFControl import STEPCAFControl_Writer
    from OCP.STEPControl import STEPControl_AsIs
    from OCP.Interface import Interface_Static
    from OCP.IFSelect import IFSelect_RetDone
    app = XCAFApp_Application.GetApplication_s(); S_ = TCollection_ExtendedString
    HERE = os.path.dirname(os.path.abspath(__file__)); OUT = os.path.join(HERE, '..', 'step', f'{o.NP}_panele'); os.makedirs(OUT, exist_ok=True); os.makedirs(os.path.join(HERE, '..', 'drewno', f'{o.NP}_panele'), exist_ok=True)
    def write(name, items, fn, asm=True):
        doc = TDocStd_Document(S_('XmlOcaf')); app.InitDocument(doc)
        ST = XCAFDoc_DocumentTool.ShapeTool_s(doc.Main()); CT = XCAFDoc_DocumentTool.ColorTool_s(doc.Main())
        if asm: root = ST.NewShape(); TDataStd_Name.Set_s(root, S_(name))
        for n, sh, col in items:
            L = ST.AddShape(sh, False); TDataStd_Name.Set_s(L, S_(n)); CT.SetColor(L, Quantity_Color(*col, Quantity_TOC_RGB), XCAFDoc_ColorSurf)
            if asm: TDataStd_Name.Set_s(ST.AddComponent(root, L, TopLoc_Location()), S_(n))
        if asm: ST.UpdateAssemblies()
        Interface_Static.SetCVal_s('write.step.schema', 'AP214IS'); Interface_Static.SetCVal_s('write.step.unit', 'MM')
        w = STEPCAFControl_Writer(); w.SetColorMode(True); w.SetNameMode(True); w.Transfer(doc, STEPControl_AsIs)
        assert w.Write(fn) == IFSelect_RetDone; print('STEP', os.path.basename(fn), os.path.getsize(fn) // 1024, 'kB', flush=True)
    def exact(n, m, tol=0.006):
        sh = m3d.occ(m); v, ns, nf, ok = m3d.check(sh); e = abs(v / m.volume() - 1)
        assert ok and ns == len(m.decompose()) and e < tol, (n, v, m.volume(), ns, ok)
        return sh
    done = {}
    for n, m, q, pr in o.parts_list():
        done[n] = exact(n, m); write(n, [(n, done[n], OAK if n.startswith('rama') else (0.09, 0.09, 0.095) if pr else (0.05, 0.05, 0.055))], os.path.join(os.path.join(HERE, '..', 'drewno', f'{o.NP}_panele') if n.startswith('rama') else OUT, f'{n}_x{q}.step'), asm=False)
    items = [(n, done[n] if n in done else exact(n, m, 0.1 if n.startswith('sruba') else 0.03) if lab != 'cable' else __import__('brep').to_brep(m), c) for n, c, m, lab in housing_parts()]
    for n, st, (w, h, t, comp), M, lab in BOARDS:
        sh = SL.load(DL + st) if st else m3d.occ(box_board(w, h, t, comp, lab))
        tr = gp_Trsf(); tr.SetValues(*[float(v) for v in M[:3, :].flatten()])
        items.append((n, BRepBuilderAPI_Transform(sh, tr, True).Shape(), BC.get(lab, (0.05, 0.2, 0.55))))
    nm = f'{o.NAME}_{o.VER}_{o.NP}p'; write(nm, items, os.path.join(HERE, '..', 'step', nm + '_zlozenie.step'))
