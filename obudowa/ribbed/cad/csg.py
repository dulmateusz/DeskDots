"""Cienka nakładka na manifold3d: te same operacje, ale każda bryła pamięta drzewo CSG,
więc można ją zamienić na dokładny B-rep (OCCT) z prawdziwymi walcami i łukami – do plików STEP.
Bryły z trójkątów (manifold) służą do STL i kontroli kolizji."""
import math, numpy as np, manifold3d as _m
OpType = _m.OpType; Mesh = _m.Mesh
class Manifold:
    __slots__ = ('m', 'n')
    def __init__(s, m, n=None):
        s.m = m if isinstance(m, _m.Manifold) else _m.Manifold(m); s.n = n or ('mesh', s.m)
    @staticmethod
    def cube(d): return Manifold(_m.Manifold.cube(list(d)), ('cube', tuple(map(float, d))))
    @staticmethod
    def cylinder(h, r, r1=None, n=40):
        r1 = r if r1 is None else r1; return Manifold(_m.Manifold.cylinder(h, r, r1, n), ('cyl', float(h), float(r), float(r1)))
    @staticmethod
    def sphere(r, n=24): return Manifold(_m.Manifold.sphere(r, n))
    @staticmethod
    def batch_hull(l): return Manifold(_m.Manifold.batch_hull([x.m for x in l]))
    @staticmethod
    def hull_points(p): return Manifold(_m.Manifold.hull_points(p))
    @staticmethod
    def batch_boolean(l, op):
        t = {OpType.Add: '+', OpType.Subtract: '-', OpType.Intersect: '^'}[op]
        return l[0] if len(l) == 1 else Manifold(_m.Manifold.batch_boolean([x.m for x in l], op), (t, [x.n for x in l]))
    @staticmethod
    def rbox(d, r, n=24):
        """prostopadłościan z zaokrąglonymi wszystkimi krawędziami"""
        s = _m.Manifold.sphere(r, n); P = [s.translate([x, y, z]) for x in (r, d[0] - r) for y in (r, d[1] - r) for z in (r, d[2] - r)]
        return Manifold(_m.Manifold.batch_hull(P), ('rbox', tuple(map(float, d)), float(r)))
    @staticmethod
    def prism(segs, z0, z1, k=9):
        """graniastosłup o obrysie z odcinków ('l', A, B) i łuków ('a', A, M, B) w płaszczyźnie xy (obieg przeciwny do zegara)"""
        P = []
        for sg in segs:
            if sg[0] == 'l': P.append(sg[1])
            else:
                A, M, B = map(np.array, sg[1:]); c, r = circ(A, M, B); a0, am, a1 = (math.atan2(*(q - c)[::-1]) for q in (A, M, B))
                da = (a1 - a0) % (2 * math.pi); da = da if (am - a0) % (2 * math.pi) < da else da - 2 * math.pi
                P += [(c[0] + r * math.cos(a0 + da * i / k), c[1] + r * math.sin(a0 + da * i / k)) for i in range(k)]
        cs = _m.CrossSection([np.array(P, dtype=np.float32)]); return Manifold(cs.extrude(z1 - z0).translate([0, 0, z0]), ('prism', tuple(segs), float(z0), float(z1)))
    def _op(s, o, t, r): return Manifold(r, (t, [s.n, o.n]))
    def __add__(s, o): return s._op(o, '+', s.m + o.m)
    def __sub__(s, o): return s._op(o, '-', s.m - o.m)
    def __xor__(s, o): return s._op(o, '^', s.m ^ o.m)
    def translate(s, v): T = np.eye(4); T[:3, 3] = v; return Manifold(s.m.translate(list(v)), ('tf', T, s.n))
    def rotate(s, a):
        T = np.eye(4)
        for ax, d in enumerate(a):
            c, q = math.cos(math.radians(d)), math.sin(math.radians(d)); R = np.eye(4); i, j = [(1, 2), (2, 0), (0, 1)][ax]; R[i, i] = R[j, j] = c; R[i, j] = -q; R[j, i] = q; T = R @ T
        return Manifold(s.m.rotate(list(a)), ('tf', T, s.n))
    def volume(s): return s.m.volume()
    def bounding_box(s): return s.m.bounding_box()
    def to_mesh(s): return s.m.to_mesh()
    def decompose(s): return [Manifold(x) for x in s.m.decompose()]
def circ(A, M, B):
    ax, ay, bx, by, cx, cy = *A, *M, *B; d = 2 * (ax * (by - cy) + bx * (cy - ay) + cx * (ay - by))
    u = ((ax*ax+ay*ay)*(by-cy) + (bx*bx+by*by)*(cy-ay) + (cx*cx+cy*cy)*(ay-by)) / d; v = ((ax*ax+ay*ay)*(cx-bx) + (bx*bx+by*by)*(ax-cx) + (cx*cx+cy*cy)*(bx-ax)) / d
    c = np.array([u, v]); return c, float(np.hypot(*(np.array(A) - c)))

# ---------------- B-rep ----------------
def occ(M):
    from OCP.gp import gp_Trsf, gp_Pnt, gp_Vec
    from OCP.BRepPrimAPI import BRepPrimAPI_MakeBox, BRepPrimAPI_MakeCylinder, BRepPrimAPI_MakeCone, BRepPrimAPI_MakePrism
    from OCP.BRepBuilderAPI import BRepBuilderAPI_Transform, BRepBuilderAPI_MakeEdge, BRepBuilderAPI_MakeWire, BRepBuilderAPI_MakeFace
    from OCP.BRepFilletAPI import BRepFilletAPI_MakeFillet
    from OCP.BRepAlgoAPI import BRepAlgoAPI_Fuse, BRepAlgoAPI_Cut, BRepAlgoAPI_Common
    from OCP.GC import GC_MakeArcOfCircle
    try: from OCP.collections import List_TopoDS_Shape as TopTools_ListOfShape          # nowsze OCP
    except ImportError: from OCP.TopTools import TopTools_ListOfShape
    from OCP.TopExp import TopExp_Explorer
    from OCP.TopAbs import TopAbs_EDGE, TopAbs_SOLID
    from OCP.TopoDS import TopoDS
    from OCP.ShapeUpgrade import ShapeUpgrade_UnifySameDomain
    from brep import to_brep
    OPS = {'+': BRepAlgoAPI_Fuse, '-': BRepAlgoAPI_Cut, '^': BRepAlgoAPI_Common}
    def tfs(sh, T):
        t = gp_Trsf(); t.SetValues(*[float(v) for v in T[:3, :].flatten()]); return BRepBuilderAPI_Transform(sh, t, True).Shape()
    def flat(n, T):
        """spłaszcza transformacje i sekwencje tych samych operacji"""
        while n[0] == 'tf': T = T @ n[1]; n = n[2]
        if n[0] in '+-^' and n[0] in OPS:
            t = n[0]; ch = [flat(c, T) for c in n[1]]; h = ch[0]
            if t == '+': out = []; [out.extend(c[1]) if c[0] == '+' else out.append(c) for c in ch]; return ('+', out)
            if t == '-':
                tools = []; [tools.extend(c[1]) if c[0] == '+' else tools.append(c) for c in ch[1:]]
                return ('-', h[1] + tools) if h[0] == '-' else ('-', [h] + tools)
            return ('^', ch)
        return ('leaf', n, T)
    def ls(l):
        L = TopTools_ListOfShape(); [L.Append(x) for x in l]; return L
    def ev(n):
        if n[0] == 'leaf':
            _, q, T = n; k = q[0]
            if k == 'cube': sh = BRepPrimAPI_MakeBox(*q[1]).Shape()
            elif k == 'cyl': sh = (BRepPrimAPI_MakeCylinder(q[2], q[1]) if abs(q[2] - q[3]) < 1e-9 else BRepPrimAPI_MakeCone(q[2], q[3], q[1])).Shape()
            elif k == 'rbox':
                b = BRepPrimAPI_MakeBox(*q[1]).Shape(); f = BRepFilletAPI_MakeFillet(b); e = TopExp_Explorer(b, TopAbs_EDGE); seen = []
                while e.More():
                    c = TopoDS.Edge(e.Current())
                    if not any(c.IsSame(x) for x in seen): seen.append(c); f.Add(q[2], c)
                    e.Next()
                sh = f.Shape()
            elif k == 'prism':
                w = BRepBuilderAPI_MakeWire(); P = lambda p: gp_Pnt(float(p[0]), float(p[1]), q[2])
                for s in q[1]:
                    ed = BRepBuilderAPI_MakeEdge(P(s[1]), P(s[2])) if s[0] == 'l' else BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(P(s[1]), P(s[2]), P(s[3])).Value()); w.Add(ed.Edge())
                sh = BRepPrimAPI_MakePrism(BRepBuilderAPI_MakeFace(w.Wire(), True).Face(), gp_Vec(0, 0, q[3] - q[2])).Shape()
            else: sh = to_brep(q[1])
            return tfs(sh, T)
        ch = [ev(c) for c in n[1]]; r = ch[0]
        # po kawałkach – stabilniej i szybciej
        step = 1 if n[0] == '^' else 40
        for i in range(1, len(ch), step):
            op = OPS[n[0]](); op.SetArguments(ls([r])); op.SetTools(ls(ch[i:i + step])); op.SetRunParallel(True); op.SetFuzzyValue(1e-5); op.Build()
            if not op.IsDone(): raise RuntimeError('boolean ' + n[0])
            r = op.Shape()
        return r
    r = ev(flat(M.n, np.eye(4)))
    u = ShapeUpgrade_UnifySameDomain(r, True, True, False); u.Build(); return u.Shape()
def check(sh):
    """(objętość, liczba brył, poprawność)"""
    from OCP.GProp import GProp_GProps
    from OCP.BRepGProp import BRepGProp
    from OCP.BRepCheck import BRepCheck_Analyzer
    from OCP.TopExp import TopExp_Explorer
    from OCP.TopAbs import TopAbs_SOLID, TopAbs_FACE
    g = GProp_GProps(); BRepGProp.VolumeProperties_s(sh, g); cnt = {}
    for t in (TopAbs_SOLID, TopAbs_FACE):
        e = TopExp_Explorer(sh, t); k = 0
        while e.More(): k += 1; e.Next()
        cnt[t] = k
    return g.Mass(), cnt[TopAbs_SOLID], cnt[TopAbs_FACE], BRepCheck_Analyzer(sh).IsValid()
