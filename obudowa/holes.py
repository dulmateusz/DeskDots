import stepload as SL, glob
from OCP.TopExp import TopExp_Explorer
from OCP.TopAbs import TopAbs_FACE
from OCP.TopoDS import TopoDS
from OCP.BRepAdaptor import BRepAdaptor_Surface
from OCP.GeomAbs import GeomAbs_Cylinder
def holes(path, rmin=1.0, rmax=1.7):
    s = SL.load(path); ex = TopExp_Explorer(s, TopAbs_FACE); out = set()
    while ex.More():
        a = BRepAdaptor_Surface(TopoDS.Face(ex.Current()))
        if a.GetType() == GeomAbs_Cylinder:
            c = a.Cylinder(); r = c.Radius(); d = c.Axis().Direction(); p = c.Location()
            if rmin <= r <= rmax and abs(abs(d.Z()) - 1) < 1e-3: out.add((round(p.X(), 2), round(p.Y(), 2), round(r, 2)))
        ex.Next()
    return sorted(out)
if __name__ == '__main__':
    for f in sorted(glob.glob('/home/claude/cad_dl/*.step')): print(f.split('/')[-1], holes(f))
