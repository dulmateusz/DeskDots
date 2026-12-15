"""Pełne złożenie DeskDots: obudowa + 3 panele LED + Matrix Portal S3 + czujniki + hub + kable.
Wynik: DeskDots_zlozenie_pelne.step (części z nazwami i kolorami) oraz rysunki z opisem (PNG).
Wymiary płytek są przybliżone (zarys płytki, bez elementów) – do sprawdzenia miejsca, nie do produkcji."""
import math, sys
import numpy as np
import manifold3d as m3d
import obudowa as o

N = 3
PX = (N // 2) * o.TW + (o.TW - o.POD_W) / 2          # lewa krawędź listwy w układzie wyświetlacza
bw, bh, bt = o.BRD
MP_Z = o.LIP_T + o.PANEL_T + 0.5                      # Matrix Portal leży na tyle panelu
MP_X0, MP_Y0 = o.TW / 2 - 32, o.H / 2 - 25            # na LEWYM panelu (wejście łańcucha paneli)
QT_MP = (MP_X0 + 60, MP_Y0 + 44, MP_Z + 3)            # gniazdo STEMMA QT na Matrix Portalu
HOLE = (o.TW * (N // 2) + o.TW / 2, o.WALL + 14)      # otwór na kable w plecach środkowego segmentu
YB = -o.POD_H + o.PT + 3                              # dół płytek leżących na kołkach (y)

def tube(pts, r=1.1):
    out = None
    for a, b in zip(pts, pts[1:]):
        s = m3d.Manifold.batch_hull([m3d.Manifold.sphere(r, 12).translate(list(a)), m3d.Manifold.sphere(r, 12).translate(list(b))])
        out = s if out is None else out + s
    return out
def board(x, y, z, w, h, t, lying=False):
    return o.box(x, y, z, x + w, y + t, z + h) if lying else o.box(x, y, z, x + w, y + h, z + t)

P = lambda x, y, z: (PX + x, y, z)                    # punkt w listwie → układ wyświetlacza
up = -o.PT - 3                                        # pod sufitem listwy
QT_OUT = [P(o.POD_W / 2, YB + 3, o.HUB_Z + bh), P(o.POD_W / 2, -10, o.D - 4), P(o.POD_W / 2, -10, o.D + 3),
          (HOLE[0], HOLE[1], o.D + 3), (HOLE[0], HOLE[1], o.D - o.BACK - 3), (HOLE[0] - 20, HOLE[1] + 6, o.D - o.BACK - 4),
          (QT_MP[0] + 30, QT_MP[1], o.D - o.BACK - 4), (QT_MP[0], QT_MP[1], QT_MP[2] + 2)]

PARTS = []  # (nazwa, kolor RGB 0..1, manifold w układzie wyświetlacza, etykieta lub None)
def add(name, col, m, lab=None): PARTS.append((name, col, m, lab))

for i in range(N):
    add(f'segment_panel_{i+1}', (0.27, 0.27, 0.30), o.segment().translate([i * o.TW, 0, 0]))
    add(f'panel_LED_64x64_{i+1}', (0.08, 0.08, 0.09), o.box(i * o.TW + 0.15, o.WALL + 0.2, o.LIP_T + 0.05, (i + 1) * o.TW - 0.15, o.H - o.WALL - 0.2, o.LIP_T + o.PANEL_T))
for i in range(1, N): add(f'lacznik_{i}', (0.95, 0.72, 0.0), o.joiner().translate([i * o.TW - 16, 0, o.D]))
add('zaslepka_lewa', (0.22, 0.22, 0.24), o.endcap()); add('zaslepka_prawa', (0.22, 0.22, 0.24), o.endcap(True).translate([N * o.TW, 0, 0]))
add('listwa_czujnikow', (0.30, 0.30, 0.34), o.pod().translate([PX, 0, 0]))
# elektronika
add('Matrix_Portal_S3', (0.16, 0.51, 0.27), board(MP_X0, MP_Y0, MP_Z, 64, 51, 1.6) + o.box(MP_X0 + 8, MP_Y0 + 14, MP_Z + 1.6, MP_X0 + 26, MP_Y0 + 32, MP_Z + 9), 'mp')
for i in range(N - 1):                                 # taśmy HUB75 między panelami
    add(f'tasma_HUB75_{i+1}', (0.62, 0.62, 0.66), o.box((i + 1) * o.TW - 40, o.H / 2 - 8, MP_Z + 0.2, (i + 1) * o.TW + 40, o.H / 2 + 8, MP_Z + 1.0), 'ribbon' if i == 0 else None)
add('LD2410C_radar', (0.75, 0.35, 0.82), board(PX + o.LD_X, -o.POD_H + o.PT + 2, o.STAND_Z, 22, 16, 1.6), 'ld')
add('APDS9960_gesty', (0.90, 0.47, 0.16), board(PX + o.APDS_X, -o.POD_H + o.PT + 2, o.STAND_Z, bw, bh, bt), 'apds')
add('TSL2591_swiatlo', (0.94, 0.78, 0.24), board(PX + o.TSL_X, -o.POD_H + o.PT + 2, o.STAND_Z, bw, bh, bt), 'tsl')
add('BME688_powietrze', (0.27, 0.59, 0.86), board(PX + o.BME_X, YB, o.AIR_Z, bw, bh, bt, True), 'bme')
add('SCD41_CO2', (0.18, 0.46, 0.78), board(PX + o.SCD_X, YB, o.AIR_Z, bw, bh, bt, True), 'scd')
add('hub_STEMMA_QT_5x', (0.35, 0.35, 0.38), board(PX + o.HUB_X, YB, o.HUB_Z, bw, bh, bt, True), 'hub')
# kable STEMMA QT (niebieskie) i przewody radaru (czerwone)
qt = (0.15, 0.45, 0.95)
add('kabel_QT_gesty', qt, tube([P(o.APDS_X + bw / 2, up + 1, o.STAND_Z + 1), P(o.APDS_X + bw / 2, up, 16), P(o.HUB_X + 3, YB + 3, o.HUB_Z + 4)]))
add('kabel_QT_swiatlo', qt, tube([P(o.TSL_X + bw / 2, up + 1, o.STAND_Z + 1), P(o.TSL_X + bw / 2, up, 16), P(o.HUB_X + bw - 3, YB + 3, o.HUB_Z + 4)]))
add('kabel_QT_BME688', qt, tube([P(o.BME_X + 3, YB + 3, o.AIR_Z + bh / 2), P(o.DV[1] + 0.8, up, o.D - o.PT - 6), P(o.HUB_X + bw - 3, YB + 3, o.HUB_Z + bh - 3)]))
add('kabel_QT_SCD41', qt, tube([P(o.SCD_X + 3, YB + 3, o.AIR_Z + bh / 2), P(o.BME_X + bw - 3, YB + 3, o.AIR_Z + bh / 2)]))
add('kabel_QT_do_Matrix_Portal', qt, tube(QT_OUT), 'qtmp')
rad = (0.85, 0.15, 0.15)
add('przewody_radaru_5V_GND_TX_RX', rad, tube([P(o.LD_X + 11, up + 1, o.STAND_Z + 1), P(o.LD_X + 11, up, 18), P(o.DV[0] + 0.8, up, o.D - o.PT - 6),
    P(o.POD_W / 2 - 4, up, o.D - 6)] + [(x - 4 if i < 2 else x - 3, y + (0 if i < 3 else 4), z) for i, (x, y, z) in enumerate(QT_OUT[1:])], 0.9), 'radw')

def tilt(V):
    A = math.radians(-o.TILT); zc = o.D / 2; py = -zc * math.sin(A); pz = zc * math.cos(A)
    c, s = math.cos(A), math.sin(A); y, z = V[:, 1] * c - V[:, 2] * s, V[:, 1] * s + V[:, 2] * c
    return np.c_[V[:, 0], y + 5 + o.POD_H - py, z + 34 - pz]
def feet():
    return [(f'nozka_wysoka_{k}', (0.47, 0.47, 0.50), o.foot(o.POD_H).translate([x, 0, 0])) for k, x in enumerate([45, N * o.TW - 45])]

if __name__ == '__main__':
    from brep import to_brep
    from OCP.gp import gp_Trsf, gp_Vec, gp_Ax1, gp_Pnt, gp_Dir
    from OCP.BRepBuilderAPI import BRepBuilderAPI_Transform
    from OCP.TDocStd import TDocStd_Document
    from OCP.TCollection import TCollection_ExtendedString
    from OCP.XCAFDoc import XCAFDoc_DocumentTool, XCAFDoc_ColorSurf
    from OCP.XCAFApp import XCAFApp_Application
    from OCP.TDataStd import TDataStd_Name
    from OCP.Quantity import Quantity_Color, Quantity_TOC_RGB
    from OCP.STEPCAFControl import STEPCAFControl_Writer
    from OCP.STEPControl import STEPControl_AsIs
    from OCP.Interface import Interface_Static
    from OCP.IFSelect import IFSelect_RetDone
    A = math.radians(-o.TILT); zc = o.D / 2; py = -zc * math.sin(A); pz = zc * math.cos(A)
    r = gp_Trsf(); r.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(1, 0, 0)), A); t2 = gp_Trsf(); t2.SetTranslation(gp_Vec(0, 5 + o.POD_H - py, 34 - pz)); TD = t2.Multiplied(r)
    app = XCAFApp_Application.GetApplication_s(); doc = TDocStd_Document(TCollection_ExtendedString('XmlOcaf')); app.InitDocument(doc)
    ST = XCAFDoc_DocumentTool.ShapeTool_s(doc.Main()); CT = XCAFDoc_DocumentTool.ColorTool_s(doc.Main())
    root = ST.NewShape(); TDataStd_Name.Set_s(root, TCollection_ExtendedString('DeskDots_3_panele_z_czujnikami'))
    items = [(n, c, m, True) for n, c, m, _ in PARTS] + [(n, c, m, False) for n, c, m in feet()]
    for n, c, m, tl in items:
        sh = to_brep(m)
        if tl: sh = BRepBuilderAPI_Transform(sh, TD, True).Shape()
        L = ST.AddShape(sh, False); TDataStd_Name.Set_s(L, TCollection_ExtendedString(n)); CT.SetColor(L, Quantity_Color(*c, Quantity_TOC_RGB), XCAFDoc_ColorSurf)
        from OCP.TopLoc import TopLoc_Location
        cl = ST.AddComponent(root, L, TopLoc_Location()); TDataStd_Name.Set_s(cl, TCollection_ExtendedString(n))
    ST.UpdateAssemblies()
    Interface_Static.SetCVal_s('write.step.schema', 'AP214IS'); Interface_Static.SetCVal_s('write.step.unit', 'MM')
    w = STEPCAFControl_Writer(); w.SetColorMode(True); w.SetNameMode(True); w.Transfer(doc, STEPControl_AsIs)
    assert w.Write('DeskDots_zlozenie_pelne.step') == IFSelect_RetDone
    print('STEP ok', len(items), 'części')
