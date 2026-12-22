"""Rysunek plexi do cięcia laserem (DXF, mm, widok Z PRZODU).
Plik główny: warstwy CIECIE i GRAWER_LOGO. Plik _opcje: dodatkowo MASKA_TYL (granica czarnego druku/folii od tyłu) i OTWOR_APDS_OPCJA (Ø7, tylko gdy gesty nie działają przez plexi)."""
import math, os, ezdxf, ryflowany as o
W, H, g, r = o.W, o.H, o.GL, o.R + o.GL
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'plexi'); os.makedirs(out, exist_ok=True)
b = math.tan(math.pi / 8); x0, y0, x1, y1 = -g, 0.0, W + g, H + g
for opt in (False, True):
    d = ezdxf.new('R2010'); d.units = 4; ms = d.modelspace(); A = lambda n: {'layer': n}
    for n, c in (('CIECIE', 1), ('GRAWER_LOGO', 5)) + ((('MASKA_TYL', 8), ('OTWOR_APDS_OPCJA', 3)) if opt else ()): d.layers.add(n, color=c)
    ms.add_lwpolyline([(x0 + r, y0, 0), (x1 - r, y0, b), (x1, y0 + r, 0), (x1, y1 - r, b), (x1 - r, y1, 0), (x0 + r, y1, b), (x0, y1 - r, 0), (x0, y0 + r, b)], format='xyb', close=True, dxfattribs=A('CIECIE'))
    for x, y, rr in o.LOGO_DOTS: ms.add_circle((W - x, y), rr, dxfattribs=A('GRAWER_LOGO'))
    if opt:
        ms.add_lwpolyline([(o.SIDE, o.CHIN), (W - o.SIDE, o.CHIN), (W - o.SIDE, o.CHIN + o.PW), (o.SIDE, o.CHIN + o.PW)], close=True, dxfattribs=A('MASKA_TYL'))
        ms.add_circle((W - o.APDS_C[0], o.APDS_C[1]), 3.5, dxfattribs=A('OTWOR_APDS_OPCJA'))
    fn = f'{out}/{o.NAME}_{o.VER}_plexi_{o.NP}p{"_opcje" if opt else ""}.dxf'; d.saveas(fn); assert not d.audit().errors; print(os.path.basename(fn), W + 2 * g, 'x', H + g)
