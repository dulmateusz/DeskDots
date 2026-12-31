# Cyfry ekranu czuwania „Zegar z kreskami”: wysokie, wąskie, z prostymi bokami i zaokrąglonymi rogami, bez półcieni.
# Dwa rozmiary (12×42 i 9×30). Wynik: src/cyfry_zegar.h i blok ZK w web/index.html. Użycie: python tools/cyfry_zegar.py
import pathlib, re, json
R = pathlib.Path(__file__).resolve().parent.parent
def make(W, H, S, ro, ri):
    def rr(x, y, x0, y0, x1, y1, r):
        if not (x0 <= x < x1 and y0 <= y < y1): return False
        px, py = x + .5, y + .5; cx = min(max(px, x0 + r), x1 - r); cy = min(max(py, y0 + r), y1 - r); return (px - cx) ** 2 + (py - cy) ** 2 <= r * r + .01
    ring = lambda x0, y0, x1, y1: {(x, y) for x in range(max(0, x0), x1) for y in range(y0, y1) if rr(x, y, x0, y0, x1, y1, ro) and not rr(x, y, x0 + S, y0 + S, x1 - S, y1 - S, ri)}
    rect = lambda x0, y0, x1, y1: {(x, y) for x in range(x0, x1) for y in range(y0, y1)}
    def diag(xa, ya, xb, yb): return {(round(xa + (xb - xa) * (y - ya) / (yb - ya)) + i, y) for y in range(ya, yb + 1) for i in range(S)}
    M = (H - S) // 2; q = H // 4; one = W - 5 if W > 9 else 5; G = {}
    G[0] = ring(0, 0, W, H); G[1] = {p for p in ring(-12, 0, one, H + 12) if p[0] >= (1 if W > 9 else 0) and p[1] < H}
    G[2] = {p for p in ring(-12, 0, W, H) if p[1] < q and (p[1] < S or p[0] > W // 2 - 1)} | diag(W - S, q, 0, H - 2 * S) | rect(0, H - 2 * S, S, H) | rect(0, H - S, W, H)
    G[3] = {p for p in ring(-12, 0, W, M + S) | ring(-12, M, W, H) if not (M <= p[1] < M + S and p[0] < W // 4)}
    b = H * 27 // 42; G[4] = diag(W // 2 - 1, 0, 0, b - 1) | rect(0, b, W, b + S) | rect(W - S - 1, H * 18 // 42, W - 1, H)
    G[5] = rect(0, 0, W - 1, S) | rect(0, 0, S, M) | ring(-12, M - S + 1, W, H); G[5] -= {(x, y) for x, y in G[5] if y >= M + 1 and False}
    G[6] = ring(0, M - S + 1, W, H) | {p for p in ring(0, 0, W, H) if p[0] < W // 2 - 1 or p[1] < H // 5}
    G[7] = rect(0, 0, W, S) | diag(W - S, S - 1, 2, H - 1); G[8] = ring(0, 0, W, M + S) | ring(0, M, W, H)
    n = {(x, M + i) for x in (0, W - 1) for i in range(S)}; G[8] -= n; G[3] -= {(W - 1, M + i) for i in range(S)}; G[9] = {(W - 1 - x, H - 1 - y) for x, y in G[6]}
    return [[one if d == 1 else W, *(sum(1 << (W - 1 - x) for x in range(W) if (x, y) in G[d]) >> (W - one if d == 1 else 0) for y in range(H))] for d in range(10)]
A, B = make(12, 42, 3, 4, 1.5), make(9, 30, 2, 3, 1.2)
if __name__ == '__main__':
    f = lambda n, D, h: 'static const uint16_t %s[10][%d] = {%s};\n' % (n, h + 1, ','.join('{%s}' % ','.join(map(str, d)) for d in D))
    (R / 'src/cyfry_zegar.h').write_text('// wygenerowane przez tools/cyfry_zegar.py: szerokość, potem wiersze\n#pragma once\n' + f('ZKA', A, 42) + f('ZKB', B, 30), encoding='utf-8')
    p = R / 'web/index.html'; s = p.read_text(encoding='utf-8'); js = '/*ZK*/const ZKD=' + json.dumps([A, B], separators=(',', ':')) + ';/*ZK*/'
    s = re.sub(r'/\*ZK\*/.*?/\*ZK\*/', lambda m: js, s, flags=re.S) if '/*ZK*/' in s else s.replace('/*FM*/const FM=', js + '\n/*FM*/const FM=', 1); p.write_text(s, encoding='utf-8')
    for D in (A, B):
        for y in range(1, len(D[0])): print('  '.join(bin(d[y])[2:].zfill(d[0]).replace('0', '.').replace('1', '#') for d in D))
