"""Złożenie DeskDots v2: obudowa (3 części + 3 pokrywy), plexi, panele, Matrix Portal S3 i czujniki (modele STEP Adafruit), hub, kable.
Wynik: DeskDots_v2_zlozenie.step + listy do rysunków (PARTS z siatkami)."""
import math, numpy as np, manifold3d as m3d
import obudowa2 as o
DL = '/home/claude/cad_dl/'
WALL, CHIN = o.WALL, o.CHIN

def M_rot(ax, deg):
    a = math.radians(deg); c, s = math.cos(a), math.sin(a)
    if ax == 'x': R = [[1, 0, 0], [0, c, -s], [0, s, c]]
    elif ax == 'y': R = [[c, 0, s], [0, 1, 0], [-s, 0, c]]
    else: R = [[c, -s, 0], [s, c, 0], [0, 0, 1]]
    M = np.eye(4); M[:3, :3] = R; return M
def M_tr(x, y, z): M = np.eye(4); M[:3, 3] = [x, y, z]; return M

# płytki: (nazwa, plik STEP albo None + wymiary pudełka, macierz, kolor, etykieta)
BOARDS = []
def front_board(name, step, size, c, lab):
    """płytka stoi za czołem listwy, czujnikiem do przodu (lokalne +z -> świat -z); środek płytki w c"""
    w, h = size
    M = M_tr(c[0] + w / 2, c[1] - h / 2, WALL + 6.9) @ M_rot('y', 180)     # x->-x, z->-z; spód płytki na z = WALL+6.9
    BOARDS.append((name, step, (w, h, 1.6, 2.0), M, lab))
front_board('LD2410C_radar', None, o.SIZES['ld'], o.LD_C, 'ld')
front_board('APDS9960_gesty', '3595_APDS9960_Sensor.step', o.SIZES['apds'], o.APDS_C, 'apds')
front_board('TSL2591_swiatlo', None, o.SIZES['tsl'], o.TSL_C, 'tsl')
def flat_board(name, step, size, x, z, lab, h0=o.FLAT_H0):
    w, d = size
    M = M_tr(x, WALL + h0, z + d) @ M_rot('x', -90)
    BOARDS.append((name, step, (w, d, 1.6, 2.0), M, lab))
FN = {'bme': ('BME688_powietrze', '5046_BME688_Sensor.step'), 'sht': ('SHT40_temp_wilg', '4485_SHT40.step'), 'scd': ('SCD41_CO2', '5187_SCD-40_C02_Sensor.step'), 'hub': ('hub_STEMMA_QT_5x', '5625_Stemma_5_Port_Hub.step')}
for k, x0, z0 in o.FLAT: flat_board(FN[k][0], FN[k][1], o.SIZES[k], x0, z0, k)
# Matrix Portal S3 równolegle do pokrywy tylnej, przyciski i USB-C przy lewym boku
mx, my, mz = o.MP_POS
BOARDS.append(('Matrix_Portal_S3', '5778_Matrix_Portal_S3.step', (64.6, 44.5, 1.6, 10.0), M_tr(mx, my, mz), 'mp'))

# INA260 – pomiar poboru, w przewodzie +5 V (zasilacz → Vin+, Vin− → panele); I2C kablem JST SH do huba
BOARDS.append(('INA260_pobor_pradu', None, (o.INA_W, o.INA_W, 1.6, 0), M_tr(o.INA_POS[0] + o.INA_W, o.INA_POS[1], o.INA_ZB) @ M_rot('y', 180), 'ina'))
def tube(pts, r=1.0):
    out = None
    for a, b in zip(pts, pts[1:]):
        s = m3d.Manifold.batch_hull([m3d.Manifold.sphere(r, 10).translate(list(a)), m3d.Manifold.sphere(r, 10).translate(list(b))])
        out = s if out is None else out + s
    return out
def bpt(name, lx, ly, lz):
    for n, st, sz, M, lab in BOARDS:
        if n == name: return tuple((M @ np.array([lx, ly, lz, 1.0]))[:3])
QT_MP = bpt('Matrix_Portal_S3', 49.0, 3.0, 3.0)
HUBP = lambda dx: bpt('hub_STEMMA_QT_5x', 12.7 + dx, 9.0, 3.0)
upz = 36.0
CABLES = [
    ('kabel_QT_gesty', (0.15, 0.45, 0.95), [bpt('APDS9960_gesty', 12.7, 17.0, -1.0), (o.APDS_C[0], CHIN - 6, upz), HUBP(-10)]),
    ('kabel_QT_swiatlo', (0.15, 0.45, 0.95), [bpt('TSL2591_swiatlo', 9.5, 15.5, -1.0), (o.TSL_C[0], CHIN - 6, upz), HUBP(10)]),
    ('kabel_QT_powietrze', (0.15, 0.45, 0.95), [bpt('BME688_powietrze', 2.0, 9.0, 3.0), (o.AIR_X[0] + 1, o.SHELF[0] - 5, 36), HUBP(10)]),
    ('kabel_QT_SHT40', (0.15, 0.45, 0.95), [bpt('SHT40_temp_wilg', 2.0, 9.0, 3.0), bpt('BME688_powietrze', 23.0, 9.0, 3.0)]),
    ('kabel_QT_SCD41', (0.15, 0.45, 0.95), [bpt('SCD41_CO2', 2.0, 11.0, 3.0), bpt('SHT40_temp_wilg', 23.0, 9.0, 3.0)]),
    ('kabel_QT_do_Matrix_Portal', (0.15, 0.45, 0.95), [HUBP(-10), (41, CHIN - 6, 36), (41, o.SHELF[1] + 4, 36), (41, QT_MP[1] - 6, 36), (QT_MP[0], QT_MP[1] - 6, 36), QT_MP]),
    ('przewody_radaru', (0.85, 0.15, 0.15), [bpt('LD2410C_radar', 11.0, 15.0, -1.0), (o.LD_C[0], CHIN - 5, 38), (44, CHIN - 5, 38), (44, o.SHELF[1] + 4, 38), (44, QT_MP[1] - 10, 38), (mx + 30, my + 2, 38)]),
    ('tasma_HUB75_MP_panel', (0.62, 0.62, 0.66), [bpt('Matrix_Portal_S3', 59.0, 23.0, -5.0), (o.X0 + 32, CHIN + 80, o.RAILZ[1] + 1)]),
    ('tasma_HUB75_1_2', (0.62, 0.62, 0.66), [(o.X0 + 128, CHIN + 80, o.RAILZ[1] + 1), (o.X0 + 160, CHIN + 80, o.RAILZ[1] + 3), (o.X0 + 192, CHIN + 80, o.RAILZ[1] + 1)]),
    ('tasma_HUB75_2_3', (0.62, 0.62, 0.66), [(o.X0 + 288, CHIN + 80, o.RAILZ[1] + 1), (o.X0 + 320, CHIN + 80, o.RAILZ[1] + 3), (o.X0 + 352, CHIN + 80, o.RAILZ[1] + 1)]),
    ('zasilanie_5V_z_zasilacza', (0.85, 0.1, 0.1), [(40, CHIN + 20, o.D + 4), (40, CHIN + 20, o.D - 8), (40, bpt('INA260_pobor_pradu', 8.9, 18.5, 4.0)[1] + 6, 36), bpt('INA260_pobor_pradu', 8.9, 18.5, 4.0)]),
    ('zasilanie_5V_do_paneli', (0.85, 0.1, 0.1), [bpt('INA260_pobor_pradu', 14.0, 18.5, 4.0), (o.INA_POS[0] + 2, o.INA_POS[1] + 30, 30), (o.X0 + 80, CHIN + 70, o.RAILZ[1] + 2)]),
    ('masa_GND', (0.12, 0.12, 0.12), [(42, CHIN + 20, o.D + 4), (42, CHIN + 20, o.D - 8), (o.X0 + 82, CHIN + 66, o.RAILZ[1] + 2)]),
    ('kabel_QT_INA260', (0.15, 0.45, 0.95), [bpt('INA260_pobor_pradu', 11.43, 2.54, 9.0), (41, o.INA_POS[1] - 2, 36), (41, o.SHELF[0] - 2, 36), (41, CHIN - 6, 34), HUBP(0)]),
]

WHITE = (0.93, 0.93, 0.92)
def housing_parts():
    S = o.split(o.shell()); C = o.split(o.back_cover()); NM = ('lewa', 'srodek', 'prawa')
    P = [(f'obudowa_{NM[i]}', WHITE, S[i], None) for i in range(3)] + [(f'pokrywa_tylna_{NM[i]}', (0.88, 0.88, 0.87), C[i], 'cover') for i in range(3)]
    P.append(('plexi_mleczna_3mm', (0.97, 0.97, 0.97), o.plexi(), 'plexi'))
    for i in range(o.NP): P.append((f'panel_LED_64x64_{i+1}', (0.08, 0.08, 0.09), o.panel(i), 'panel'))
    for n, c, m in o.logo_inlays(): P.append((n, c, m, 'logo'))
    for i, p in enumerate(o.button_pins()): P.append((f'popychacz_przycisku_{i+1}', (0.95, 0.70, 0.0), p, 'btn'))
    for k, x in enumerate((70.0, o.W - 70.0)): P.append((f'podstawka_{k+1}', WHITE, o.foot().translate([x, 0, 0]), 'foot'))
    for n, c, pts in CABLES: P.append((n, c, tube(pts, 1.4 if 'tasma' in n else 1.0), 'cable'))
    return P

def box_board(w, h, t, comp, kind=None):
    b = o.box(0, 0, 0, w, h, t)
    if kind == 'tsl':   # TSL2591: 19,05 x 16,51, 2 otwory Ø2,54 u góry, czujnik na środku, złącza 6 pinów u dołu
        for lx, ly in o.HOLES['tsl']: b = b - o.cyl('z', (lx, ly), -1, t + 1, 1.27)
        return b + o.box(w / 2 - 1.5, h / 2 - 1.5, t, w / 2 + 1.5, h / 2 + 1.5, t + 1.2) + o.box(2, 0.8, -2.5, w - 2, 3.3, 0)
    if kind == 'ina':   # INA260 (wymiary z Adafruit-INA260-PCB .brd): płytka 22,86 x 22,86, otwory Ø2,5 (2,54; 20,32) i (20,32; 20,32), zacisk 5,08 mm (2 tory) u góry, układ, złącze 8 pinów u dołu (piny do przodu)
        for lx, ly in o.INA_HOLES: b = b - o.cyl('z', (lx, ly), -1, t + 1, 1.25)
        b = b + o.box(w / 2 - 5.08, 19.05 - 3.8, t, w / 2 + 5.08, 22.85, t + 10.0)        # zacisk 5,08 mm, środek (11,43; 19,05) z pliku .brd Adafruit
        for cx in (w / 2 - 2.54, w / 2 + 2.54): b = b - o.cyl('z', (cx, 19.05), t + 7.0, t + 10.1, 1.3)
        b = b + o.box(11.43 - 2.5, 10.16 - 2.2, t, 11.43 + 2.5, 10.16 + 2.2, t + 1.0)   # INA260 (TSSOP16)
        b = b + o.box(w / 2 - 10.16, 1.27, t, w / 2 + 10.16, 3.81, t + 2.5)             # listwa 8 pinów
        for i in range(8): b = b + o.box(w / 2 - 8.89 + i * 2.54 - 0.32, 2.22, t + 2.5, w / 2 - 8.89 + i * 2.54 + 0.32, 2.86, t + 8.5)
        return b
    if kind == 'ld':    # LD2410C: 22 x 16, 5 pinów (TX RX OUT GND VCC) co 2,54 u góry, antena na przodzie
        return b + o.box(3, 2, t, 19, 11, t + 0.6) + o.box(11 - 6.35 - 1.27, h - 3.8, -8.5, 11 + 6.35 + 1.27, h - 1.3, 0)
    return b + o.box(w * 0.3, h * 0.3, t, w * 0.7, h * 0.7, t + comp)

if __name__ == '__main__':
    import sys
    from brep import to_brep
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
    app = XCAFApp_Application.GetApplication_s(); doc = TDocStd_Document(TCollection_ExtendedString('XmlOcaf')); app.InitDocument(doc)
    ST = XCAFDoc_DocumentTool.ShapeTool_s(doc.Main()); CT = XCAFDoc_DocumentTool.ColorTool_s(doc.Main())
    root = ST.NewShape(); TDataStd_Name.Set_s(root, TCollection_ExtendedString('DeskDots_v2'))
    def put(name, shape, col):
        L = ST.AddShape(shape, False); TDataStd_Name.Set_s(L, TCollection_ExtendedString(name)); CT.SetColor(L, Quantity_Color(*col, Quantity_TOC_RGB), XCAFDoc_ColorSurf)
        cl = ST.AddComponent(root, L, TopLoc_Location()); TDataStd_Name.Set_s(cl, TCollection_ExtendedString(name))
    for n, c, m, lab in housing_parts(): put(n, to_brep(m), c); print('ok', n, flush=True)
    BC = {'ld': (0.55, 0.25, 0.65), 'tsl': (0.1, 0.25, 0.55), 'ina': (0.05, 0.2, 0.55)}
    for n, st, (w, h, t, comp), M, lab in BOARDS:
        sh = SL.load(DL + st) if st else to_brep(box_board(w, h, t, comp, lab))
        tr = gp_Trsf(); tr.SetValues(*[float(v) for v in M[:3, :].flatten()])
        put(n, BRepBuilderAPI_Transform(sh, tr, True).Shape(), BC.get(lab, (0.05, 0.25, 0.55)) if not st else (0.05, 0.2, 0.55) if lab != 'mp' else (0.1, 0.1, 0.1)); print('ok', n, flush=True)
    ST.UpdateAssemblies()
    Interface_Static.SetCVal_s('write.step.schema', 'AP214IS'); Interface_Static.SetCVal_s('write.step.unit', 'MM')
    w = STEPCAFControl_Writer(); w.SetColorMode(True); w.SetNameMode(True); w.Transfer(doc, STEPControl_AsIs)
    assert w.Write('DeskDots_v2_zlozenie.step') == IFSelect_RetDone; print('STEP ok')
