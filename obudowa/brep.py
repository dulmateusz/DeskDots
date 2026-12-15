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

