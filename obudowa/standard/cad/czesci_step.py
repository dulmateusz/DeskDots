"""Osobny plik STEP każdej części v3.7 (dokładny B-rep z drzewa CSG) → ../step/<NP>_panele. Użycie: DD_NP=3 python3 czesci_step.py"""
import os, csg, obudowa3 as o
o.m3d = csg
def rprism(x0, y0, x1, y1, r, z0, z1, n=48):      # dokładne łuki w STEP
    q = r * (1 - 0.5 ** 0.5)
    return csg.Manifold.prism([('l', (x0 + r, y0), (x1 - r, y0)), ('a', (x1 - r, y0), (x1 - q, y0 + q), (x1, y0 + r)), ('l', (x1, y0 + r), (x1, y1 - r)), ('a', (x1, y1 - r), (x1 - q, y1 - q), (x1 - r, y1)),
        ('l', (x1 - r, y1), (x0 + r, y1)), ('a', (x0 + r, y1), (x0 + q, y1 - q), (x0, y1 - r)), ('l', (x0, y1 - r), (x0, y0 + r)), ('a', (x0, y0 + r), (x0 + q, y0 + q), (x0 + r, y0))], z0, z1)
o.rprism = rprism
o.rbox = lambda x0, y0, z0, x1, y1, z1, r, n=24: csg.Manifold.rbox([x1 - x0, y1 - y0, z1 - z0], r, n).translate([x0, y0, z0])
from OCP.TDocStd import TDocStd_Document
from OCP.TCollection import TCollection_ExtendedString as S_
from OCP.XCAFDoc import XCAFDoc_DocumentTool
from OCP.XCAFApp import XCAFApp_Application
from OCP.TDataStd import TDataStd_Name
from OCP.STEPCAFControl import STEPCAFControl_Writer
from OCP.STEPControl import STEPControl_AsIs
from OCP.IFSelect import IFSelect_RetDone
def parts():
    S, C = o.split(o.shell()), o.split(o.back_cover()); P = []
    for i, n in enumerate(o.MOD_NAMES): P += [(f'modul_{n}', S[i], 1), (f'pokrywa_{n}', C[i], 1)]
    P += [(f'slupek_{k+1}', o.bar(k), 1) for k in range(o.NP + 1)] + [(f'popychacz_{i+1}', p, 1) for i, p in enumerate(o.button_pins())]
    return P + [('plexi', o.plexi(), 1), ('wspornik_matrix_portal', o.mp_bracket(), 1), ('grzebien_popychaczy', o.comb(), 1),
                ('nozka_prosta', o.foot(), 2), ('nozka_pochylona_6st', o.foot(6.0, 'table'), 2), ('kolek_3mm', o.dowel(), 2 * (o.NP - 1)), ('pianka_komory_wzor_EPDM', o.chamber_foam(), 1)]
if __name__ == '__main__':
    app = XCAFApp_Application.GetApplication_s(); OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'step', f'{o.NP}_panele'); os.makedirs(OUT, exist_ok=True)
    for n, m, q in parts():
        sh = csg.occ(m); v, ns, nf, ok = csg.check(sh); e = abs(v / m.volume() - 1); assert ok and ns == len(m.decompose()) and e < 0.012, (n, v, m.volume(), ns, ok)
        doc = TDocStd_Document(S_('XmlOcaf')); app.InitDocument(doc); L = XCAFDoc_DocumentTool.ShapeTool_s(doc.Main()).AddShape(sh, False); TDataStd_Name.Set_s(L, S_(n))
        w = STEPCAFControl_Writer(); w.SetNameMode(True); w.Transfer(doc, STEPControl_AsIs); assert w.Write(f'{OUT}/{n}_x{q}.step') == IFSelect_RetDone; print('STEP', n, f'{e:.2%}', flush=True)
