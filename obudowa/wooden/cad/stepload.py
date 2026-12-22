"""Wczytanie modeli STEP (Adafruit) i siatka do podglądu."""
import numpy as np
from OCP.STEPControl import STEPControl_Reader
from OCP.Bnd import Bnd_Box
from OCP.BRepBndLib import BRepBndLib
from OCP.BRepMesh import BRepMesh_IncrementalMesh
from OCP.TopExp import TopExp_Explorer
from OCP.TopAbs import TopAbs_FACE
from OCP.TopoDS import TopoDS
from OCP.BRep import BRep_Tool
from OCP.TopLoc import TopLoc_Location
def load(path):
    r = STEPControl_Reader(); assert r.ReadFile(path) == 1; r.TransferRoots(); return r.OneShape()
def bbox(sh):
    b = Bnd_Box(); BRepBndLib.Add_s(sh, b); a, c = b.CornerMin(), b.CornerMax(); return np.array([a.X(), a.Y(), a.Z()]), np.array([c.X(), c.Y(), c.Z()])
def mesh(sh, defl=0.15):
    BRepMesh_IncrementalMesh(sh, defl, False, 0.5, True); V = []; F = []; off = 0
    ex = TopExp_Explorer(sh, TopAbs_FACE)
    while ex.More():
        f = TopoDS.Face(ex.Current()); loc = TopLoc_Location(); tr = BRep_Tool.Triangulation_s(f, loc)
        if tr is not None:
            T = loc.Transformation(); n = tr.NbNodes()
            pts = [tr.Node(i + 1).Transformed(T) for i in range(n)]; V += [[p.X(), p.Y(), p.Z()] for p in pts]
            for i in range(tr.NbTriangles()):
                a, b, c = tr.Triangle(i + 1).Get(); F.append([a - 1 + off, b - 1 + off, c - 1 + off])
            off += n
        ex.Next()
    return np.array(V, float), np.array(F, int)
