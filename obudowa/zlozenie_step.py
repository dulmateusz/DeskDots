"""Złożenie DeskDots (3 panele + listwa z czujnikami) do pliku STEP (AP214, z nazwami i kolorami części).
Bryły z manifold3d → B-rep (płaskie ściany scalone, walce zostają jako fasetki)."""
import math, sys
import numpy as np
import obudowa as o
from OCP.gp import gp_Pnt, gp_Trsf, gp_Vec, gp_Ax1, gp_Dir
from OCP.BRepBuilderAPI import BRepBuilderAPI_MakePolygon, BRepBuilderAPI_MakeFace, BRepBuilderAPI_Sewing, BRepBuilderAPI_MakeSolid, BRepBuilderAPI_Transform
from OCP.TopoDS import TopoDS
from OCP.TopAbs import TopAbs_SHELL
from OCP.TopExp import TopExp_Explorer
from OCP.ShapeUpgrade import ShapeUpgrade_UnifySameDomain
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

N = int(sys.argv[1]) if len(sys.argv) > 1 else 3

def to_brep(m):
    mg = m.to_mesh(); V = np.asarray(mg.vert_properties)[:, :3]; T = np.asarray(mg.tri_verts)
    sew = BRepBuilderAPI_Sewing(1e-3)
    P = [gp_Pnt(*map(float, v)) for v in V]
    for a, b, c in T:
        pg = BRepBuilderAPI_MakePolygon(P[a], P[b], P[c], True)
        f = BRepBuilderAPI_MakeFace(pg.Wire(), True)
        if f.IsDone(): sew.Add(f.Face())
    sew.Perform(); sh = sew.SewedShape()
    ms = BRepBuilderAPI_MakeSolid()
    ex = TopExp_Explorer(sh, TopAbs_SHELL)
    while ex.More(): ms.Add(TopoDS.Shell(ex.Current())); ex.Next()
    u = ShapeUpgrade_UnifySameDomain(ms.Solid(), True, True, False); u.Build()
    return u.Shape()

# --- części (jak w druku) ---
parts = {
    'segment_panel': (o.segment(), (0.27, 0.27, 0.30)),
    'lacznik': (o.joiner(), (0.95, 0.72, 0.0)),
    'zaslepka_lewa': (o.endcap(), (0.22, 0.22, 0.24)),
    'zaslepka_prawa': (o.endcap(True), (0.22, 0.22, 0.24)),
    'nozka_wysoka': (o.foot(o.POD_H), (0.47, 0.47, 0.50)),
    'listwa_czujnikow': (o.pod(), (0.30, 0.30, 0.34)),
    'panel_LED_P2.5_64x64': (o.box(0.15, o.WALL + 0.2, o.LIP_T + 0.05, o.TW - 0.15, o.H - o.WALL - 0.2, o.LIP_T + o.PANEL_T), (0.07, 0.07, 0.08)),
    'Matrix_Portal_S3': (o.box(0, 0, 0, 64, 51, 1.6) + o.box(10, 15, 1.6, 30, 35, 8), (0.16, 0.51, 0.27)),
}
shapes = {k: to_brep(m) for k, (m, c) in parts.items()}
print('B-rep gotowe')

def trsf_display(x=0, y=0, z=0):
    """Ustawienie elementu w układzie wyświetlacza: przesunięcie, potem odchylenie o TILT i posadzenie w nóżkach."""
    A = math.radians(-o.TILT); zc = o.D / 2
    py = -zc * math.sin(A); pz = zc * math.cos(A)
    t1 = gp_Trsf(); t1.SetTranslation(gp_Vec(x, y, z))
    r = gp_Trsf(); r.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(1, 0, 0)), A)
    t2 = gp_Trsf(); t2.SetTranslation(gp_Vec(0, 5 + o.POD_H - py, 34 - pz))
    return t2.Multiplied(r.Multiplied(t1))
def trsf(x=0, y=0, z=0):
    t = gp_Trsf(); t.SetTranslation(gp_Vec(x, y, z)); return t

place = []
for i in range(N): place.append(('segment_panel', trsf_display(i * o.TW)))
for i in range(N): place.append(('panel_LED_P2.5_64x64', trsf_display(i * o.TW)))
for i in range(N): place.append(('Matrix_Portal_S3', trsf_display(i * o.TW + o.TW / 2 - 32, o.H / 2 - 25, o.LIP_T + o.PANEL_T + 0.5)))
for i in range(1, N): place.append(('lacznik', trsf_display(i * o.TW - 16, 0, o.D)))
place.append(('zaslepka_lewa', trsf_display(0)))
place.append(('zaslepka_prawa', trsf_display(N * o.TW)))
mid = (N // 2) * o.TW
place.append(('listwa_czujnikow', trsf_display(mid + (o.TW - o.POD_W) / 2)))
for x in ([o.TW / 2] if N == 1 else [45, N * o.TW - 45]): place.append(('nozka_wysoka', trsf(x)))

app = XCAFApp_Application.GetApplication_s()
doc = TDocStd_Document(TCollection_ExtendedString('XmlOcaf')); app.InitDocument(doc)
ST = XCAFDoc_DocumentTool.ShapeTool_s(doc.Main()); CT = XCAFDoc_DocumentTool.ColorTool_s(doc.Main())
root = ST.NewShape(); TDataStd_Name.Set_s(root, TCollection_ExtendedString(f'DeskDots_{N}_panele'))
lab = {}
for k, s in shapes.items():
    L = ST.AddShape(s, False); TDataStd_Name.Set_s(L, TCollection_ExtendedString(k))
    c = parts[k][1]; CT.SetColor(L, Quantity_Color(*c, Quantity_TOC_RGB), XCAFDoc_ColorSurf); lab[k] = L
for k, t in place:
    ST.AddComponent(root, lab[k], TopLoc_Location(t))
ST.UpdateAssemblies()
Interface_Static.SetCVal_s('write.step.schema', 'AP214IS'); Interface_Static.SetCVal_s('write.step.unit', 'MM')
w = STEPCAFControl_Writer(); w.SetColorMode(True); w.SetNameMode(True)
w.Transfer(doc, STEPControl_AsIs)
out = f'DeskDots_zlozenie_{N}_panele.step'
assert w.Write(out) == IFSelect_RetDone
print(out)
