# DeskDots: ikony 24×24 powiadomień UniFi Network. Jeden rysunek → src/nt_ikony.h (urządzenie) i sim/index.html (symulator, z niego miniatury).
# Kolory: . puste, 1 główny, 2 biały, 3 szary, 4 czerwony, 5 główny przygaszony, 6 zielony, 7 bursztynowy
import os, re, math
R_ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
G = None
def P(x, y, c):
    x, y = int(round(x)), int(round(y))
    if 0 <= x < 24 and 0 <= y < 24: G[y][x] = c
def R(x, y, w, h, c): [P(x + i, y + j, c) for j in range(h) for i in range(w)]
def F(x, y, w, h, c): R(x, y, w, 1, c); R(x, y + h - 1, w, 1, c); R(x, y, 1, h, c); R(x + w - 1, y, 1, h, c)
def D(cx, cy, r, c): [P(cx + x, cy + y, c) for y in range(-r, r + 1) for x in range(-r, r + 1) if x * x + y * y <= r * r + r]
def O(cx, cy, r, c, a0=0, a1=360):
    for a in range(a0 * 2, a1 * 2): P(cx + r * math.cos(a * math.pi / 360), cy + r * math.sin(a * math.pi / 360), c)
def L(x0, y0, x1, y1, c, w=1):
    n = int(max(abs(x1 - x0), abs(y1 - y0), 1) * 2)
    for i in range(n + 1): R(round(x0 + (x1 - x0) * i / n), round(y0 + (y1 - y0) * i / n), w, w, c)
def X(cx, cy, r=3, c=4): D(cx, cy, r + 2, 0); L(cx - r, cy - r, cx + r, cy + r, c, 2); L(cx - r, cy + r, cx + r, cy - r, c, 2)
def OK(cx, cy): D(cx, cy, 5, 0); D(cx, cy, 4, 6); L(cx - 2, cy, cx - 1, cy + 1, 0); L(cx - 1, cy + 1, cx + 2, cy - 2, 0)
def EX(cx, cy): D(cx, cy, 5, 0); D(cx, cy, 4, 4); R(cx, cy - 3, 1, 4, 2); P(cx, cy + 2, 2)
def phone(x=5, c=1): R(x, 1, 12, 21, c); R(x + 2, 4, 8, 13, 0); R(x + 5, 19, 2, 1, 0)
def wifi(cx, cy, c=1):
    for r in (4, 8, 12): O(cx, cy, r, c, 225, 315); O(cx, cy, r - 1, c, 225, 315)
    D(cx, cy, 1, c)
def port(c=1): F(3, 4, 18, 16, c); F(4, 5, 16, 14, c); R(6, 8, 12, 8, 5); [R(7 + i * 3, 7, 1, 4, 7) for i in range(4)]; R(9, 16, 6, 2, 5)
def shield(c=1):
    for y in range(22): w = 9 if y < 11 else round(9 * math.sqrt(max(0, 1 - ((y - 11) / 11) ** 2))); R(12 - w, 1 + y, 2 * w + 1, 1, c)
    for y in range(18): w = 6 if y < 9 else round(6 * math.sqrt(max(0, 1 - ((y - 9) / 9) ** 2))); R(12 - w, 4 + y - 1, 2 * w + 1, 1, 0 if c != 5 else 0)
def bolt(x, y, c=7): L(x + 5, y, x, y + 7, c, 2); L(x, y + 7, x + 6, y + 7, c, 2); L(x + 6, y + 7, x + 1, y + 14, c, 2)
def lock(c=1, op=False): O(12, 8, 5, 3, 180, 360) if not op else O(16, 7, 5, 3, 180, 360); [R(7 if not op else 11, 8, 2, 4, 3), R(16, 8, 2, 4, 3) if not op else None]; R(4, 12, 17, 10, c); R(12, 15, 1, 4, 0); D(12, 15, 1, 0)
def ar(x, y, d, c, n=4):   # grot: 0 prawo, 1 lewo, 2 góra, 3 dół
    for i in range(n): R(*((x + i, y - (n - 1 - i), 1, 2 * (n - 1 - i) + 1) if d == 0 else (x - i, y - (n - 1 - i), 1, 2 * (n - 1 - i) + 1) if d == 1 else (x - (n - 1 - i), y - i, 2 * (n - 1 - i) + 1, 1) if d == 2 else (x - (n - 1 - i), y + i, 2 * (n - 1 - i) + 1, 1)), c)
def globe(c=1): O(12, 12, 10, c); O(12, 12, 9, c); L(2, 12, 22, 12, c); L(12, 2, 12, 22, c); [O(12, 12, 10, 0, 0, 0)]; [P(12 + s * 5 * math.cos(a / 30), 12 + 10 * math.sin(a / 30), c) for s in (-1, 1) for a in range(-47, 48)]
def gear(cx, cy, r, c):
    for k in range(8): a = k * math.pi / 4; L(cx, cy, cx + (r + 2.4) * math.cos(a), cy + (r + 2.4) * math.sin(a), c, 2)
    D(cx, cy, r, c); D(cx, cy, max(1, r // 2), 0)
def three(c=1): L(12, 5, 5, 18, 5, 2); L(12, 5, 19, 18, 5, 2); L(5, 18, 19, 18, 5, 2); D(12, 5, 4, c); D(5, 18, 4, c); D(19, 18, 4, c)
def ap(c=1): D(12, 12, 10, c); D(12, 12, 7, 0); D(12, 12, 3, c)
I = {}
def icon(name, col):
    def w(f):
        global G; G = [[0] * 24 for _ in range(24)]; f(); I[name] = (col, ["".join(str(v) if v else "." for v in r) for r in G])
    return w
A, B, V, K, Z, S = (242,184,0), (0,190,255), (200,140,255), (255,60,50), (40,220,90), (150,190,230)
icon("devon", Z)(lambda: (phone(3, 1), OK(18, 18)))
icon("devoff", S)(lambda: (phone(3, 3), X(18, 18)))
icon("traf", A)(lambda: ([R(2 + i * 5, 21 - h, 4, h, 1) for i, h in enumerate((5, 9, 13, 18))], L(2, 11, 10, 3, 2), ar(12, 3, 0, 2, 3)))
icon("mat", V)(lambda: (three(), OK(19, 6)))
icon("matoff", S)(lambda: (three(3), X(19, 6, 2)))
icon("batlow", K)(lambda: (R(9, 0, 6, 2, 3), F(5, 2, 14, 21, 3), F(6, 3, 12, 19, 3), R(8, 17, 8, 4, 1)))
icon("roam", B)(lambda: (O(5, 17, 4, 3), D(5, 17, 1, 3), O(19, 17, 4, 1), D(19, 17, 2, 1), O(12, 13, 8, 2, 200, 340), ar(19, 8, 3, 2, 3)))
icon("rep", S)(lambda: (R(4, 1, 16, 22, 2), [R(7, 5 + i * 3, 10, 1, 3) for i in range(3)], R(7, 17, 2, 3, 7), R(11, 15, 2, 5, 6), R(15, 13, 2, 7, 4)))
icon("port", A)(lambda: (port(), EX(18, 18)))
icon("portx", K)(lambda: (port(3), X(18, 18)))
icon("portset", B)(lambda: (port(), OK(18, 18)))
icon("ping", A)(lambda: (R(10, 0, 5, 2, 3), O(12, 13, 9, 1), O(12, 13, 10, 1), L(12, 13, 12, 7, 2, 2), L(12, 13, 16, 16, 4, 2)))
icon("loss", A)(lambda: ([R(1 + i * 6, 9, 4, 6, 1 if i != 2 else 0) for i in range(4)], F(13, 9, 4, 6, 4), L(12, 4, 17, 7, 4), L(17, 4, 12, 7, 4), L(2, 19, 20, 19, 3), ar(20, 19, 0, 3, 3)))
icon("sim", B)(lambda: (R(5, 1, 14, 22, 1), [R(5, 1 + i, 5 - i, 1, 0) for i in range(5)], R(8, 10, 9, 9, 7), F(8, 10, 9, 9, 0), L(8, 14, 16, 14, 0), L(12, 10, 12, 18, 0)))
icon("ipch", B)(lambda: (globe(), D(18, 18, 6, 0), O(18, 18, 4, 7, 30, 180), O(18, 18, 4, 7, 210, 360), ar(22, 20, 3, 7, 2), ar(14, 17, 2, 7, 2)))
icon("gauge", A)(lambda: ([O(12, 17, r, 6, 180, 240) or O(12, 17, r, 7, 240, 300) or O(12, 17, r, 4, 300, 360) for r in (9, 10, 11)], L(12, 17, 18, 11, 2, 2), D(12, 17, 2, 2)))
icon("dup", A)(lambda: (F(1, 3, 15, 13, 1), F(8, 9, 15, 13, 2), R(9, 10, 6, 5, 4)))
icon("plug", A)(lambda: (R(6, 1, 2, 6, 3), R(15, 1, 2, 6, 3), R(3, 7, 17, 6, 1), [R(4 + i, 13 + i, 15 - 2 * i, 1, 1) for i in range(5)], R(11, 18, 2, 5, 3), EX(19, 18)))
icon("ups", A)(lambda: (F(1, 5, 20, 14, 3), F(2, 6, 18, 12, 3), R(21, 9, 2, 6, 3), R(4, 8, 14, 8, 5), bolt(8, 4, 2)))
icon("upsx", K)(lambda: (F(1, 5, 20, 14, 3), F(2, 6, 18, 12, 3), R(21, 9, 2, 6, 3), R(4, 8, 14, 8, 1), R(11, 7, 2, 6, 2), R(11, 15, 2, 2, 2)))
icon("pwr", Z)(lambda: ([O(12, 13, r, 1, -50, 230) for r in (8, 9)], R(11, 1, 3, 11, 1)))
icon("pwroff", K)(lambda: ([O(12, 13, r, 3, -50, 230) for r in (8, 9)], R(11, 1, 3, 11, 3), X(18, 18)))
icon("relay", K)(lambda: (D(12, 13, 6, 1), R(6, 13, 13, 6, 1), R(4, 19, 17, 3, 3), R(9, 10, 2, 5, 2), L(12, 1, 12, 4, 7), L(3, 5, 5, 7, 7), L(21, 5, 19, 7, 7), L(1, 12, 3, 12, 7), L(21, 12, 23, 12, 7)))
icon("shield", Z)(lambda: (shield(), L(8, 11, 11, 14, 1, 2), L(11, 14, 16, 8, 1, 2)))
icon("shlock", A)(lambda: (shield(), O(12, 9, 2, 2, 180, 360), R(9, 10, 7, 5, 2), P(12, 12, 0)))
icon("threat", K)(lambda: ([R(12 - round(i * .52), 1 + i, 2 * round(i * .52) + 1, 1, 1) for i in range(21)], [R(12 - round(i * .5), 6 + i, 2 * round(i * .5) + 1, 1, 0) for i in range(14)], R(11, 9, 3, 6, 2), R(11, 17, 3, 2, 2)))
icon("vpn", Z)(lambda: lock())
icon("vpnoff", K)(lambda: lock(1, True))
icon("admin", B)(lambda: (D(9, 6, 5, 1), [R(9 - 3 - min(5, i), 13 + i, 7 + 2 * min(5, i), 1, 1) for i in range(9)], D(18, 17, 6, 0), O(18, 14, 3, 7), L(18, 17, 18, 23, 7), R(18, 20, 3, 1, 7), R(18, 22, 3, 1, 7)))
icon("gearc", S)(lambda: gear(11, 11, 7, 1))
icon("gearx", K)(lambda: (gear(11, 11, 7, 3), X(18, 18)))
icon("fan", A)(lambda: (O(12, 12, 11, 3), [D(round(12 + 5 * math.cos(k * 2.094 - .5)), round(12 + 5 * math.sin(k * 2.094 - .5)), 3, 1) for k in range(3)], D(12, 12, 2, 2), EX(19, 19)))
icon("tbl", A)(lambda: [R(2 + x * 5, 2 + y * 5, 4, 4, 4 if y == 3 and x == 3 else 1) for y in range(4) for x in range(4)])
icon("tblf", K)(lambda: [R(2 + x * 5, 2 + y * 5, 4, 4, 1) for y in range(4) for x in range(4)])
icon("apadd", Z)(lambda: (ap(3), D(18, 18, 6, 0), R(14, 17, 9, 3, 6), R(17, 14, 3, 9, 6)))
icon("stack", B)(lambda: [(R(2, 3 + i * 7, 20, 5, 1), [R(4 + k * 3, 5 + i * 7, 1, 1, 6) for k in range(4)]) for i in range(3)])
icon("stackx", K)(lambda: ([(R(2, 3 + i * 7, 20, 5, 3), [R(4 + k * 3, 5 + i * 7, 1, 1, 7) for k in range(4)]) for i in range(3)], X(18, 18)))
icon("linkx", K)(lambda: (O(6, 12, 5, 3), O(6, 12, 4, 3), O(18, 12, 5, 3), O(18, 12, 4, 3), R(10, 5, 4, 14, 0), L(12, 2, 10, 7, 1), L(12, 17, 14, 22, 1)))
icon("listx", A)(lambda: ([(R(2, 3 + i * 5, 3, 3, 1), R(7, 4 + i * 5, 14, 1, 3)) for i in range(4)], X(18, 18)))
icon("vlan", A)(lambda: (R(8, 1, 8, 6, 1), L(12, 7, 12, 11, 3), L(4, 11, 20, 11, 3), L(4, 11, 4, 15, 3), L(20, 11, 20, 15, 3), R(1, 15, 8, 6, 1), F(15, 15, 8, 6, 4), L(16, 16, 21, 19, 4)))
icon("route", B)(lambda: (L(2, 12, 9, 12, 1, 2), L(9, 12, 15, 5, 1, 2), L(9, 12, 15, 19, 3, 2), ar(16, 5, 0, 1), L(14, 5, 16, 5, 1), ar(16, 19, 0, 3), D(3, 12, 2, 2)))
icon("routeok", Z)(lambda: (L(2, 12, 9, 12, 1, 2), L(9, 12, 15, 5, 1, 2), ar(16, 5, 0, 1), D(3, 12, 2, 2), OK(18, 18)))
icon("loop", K)(lambda: ([O(12, 12, r, 1, 20, 160) or O(12, 12, r, 1, 200, 340) for r in (8, 9)], ar(21, 11, 3, 1, 5), ar(3, 13, 2, 1, 5), R(11, 8, 2, 5, 2), R(11, 15, 2, 2, 2)))
icon("radar", Z)(lambda: (O(12, 12, 11, 1), O(12, 12, 6, 5), [L(12, 12, 12 + 10 * math.cos(a / 20), 12 - 10 * math.sin(a / 20), 5) for a in range(0, 16)], L(12, 12, 19, 5, 1), D(7, 8, 1, 4), D(12, 12, 1, 1)))
icon("chan", B)(lambda: (wifi(12, 14), ar(20, 20, 0, 7), ar(4, 20, 1, 7), L(5, 20, 19, 20, 7)))
icon("wifiex", K)(lambda: (wifi(11, 19), EX(18, 18)))
icon("wifix", A)(lambda: (wifi(11, 19), X(18, 18)))
icon("mesh", B)(lambda: (L(4, 4, 20, 4, 5), L(4, 4, 4, 20, 5), L(20, 4, 20, 20, 5), L(4, 20, 20, 20, 5), L(4, 4, 20, 20, 5), L(20, 4, 4, 20, 5), D(4, 4, 3, 1), D(20, 4, 3, 1), D(4, 20, 3, 1), D(20, 20, 3, 1), D(12, 12, 3, 2)))
icon("clockx", A)(lambda: (O(11, 11, 9, 1), O(11, 11, 10, 1), L(11, 11, 11, 5, 2, 2), L(11, 11, 15, 11, 2, 2), EX(19, 19)))
def cam(c=1): R(3, 5, 15, 10, c); D(17, 10, 4, 3); D(17, 10, 2, 0); R(5, 7, 6, 1, 2); L(8, 15, 5, 21, 3, 2); R(2, 21, 9, 2, 3)
def person(cx, c=1): D(cx, 6, 4, c); [R(cx - 2 - min(3, i // 2), 12 + i, 5 + 2 * min(3, i // 2), 1, c) for i in range(10)]
icon("eye", V)(lambda: ([(P(x, 12 - 7 * math.sin((x - 1) / 21 * math.pi), 1), P(x, 12 + 7 * math.sin((x - 1) / 21 * math.pi), 1), P(x, 13 - 7 * math.sin((x - 1) / 21 * math.pi), 1), P(x, 11 + 7 * math.sin((x - 1) / 21 * math.pi), 1)) for x in range(1, 23)], D(12, 12, 4, 1), D(12, 12, 1, 2), L(20, 1, 20, 5, 7), L(18, 3, 22, 3, 7)))
icon("paw", A)(lambda: (D(12, 16, 5, 1), R(8, 17, 9, 4, 1), D(5, 10, 2, 1), D(10, 5, 2, 1), D(15, 5, 2, 1), D(20, 10, 2, 1)))
icon("linecr", K)(lambda: (person(8, 2), [R(17, 1 + i * 4, 2, 3, 1) for i in range(6)], L(12, 14, 21, 14, 7), ar(21, 14, 0, 7, 3)))
icon("loit", A)(lambda: (person(8), D(18, 17, 6, 0), O(18, 17, 5, 2), L(18, 17, 18, 14, 2), L(18, 17, 20, 17, 2)))
icon("idle", A)(lambda: (R(1, 6, 16, 14, 1), R(7, 6, 4, 14, 2), R(1, 6, 16, 2, 5), D(18, 17, 6, 0), O(18, 17, 5, 2), L(18, 17, 18, 14, 2), L(18, 17, 20, 17, 2)))
icon("motion", B)(lambda: (D(15, 4, 3, 1), L(13, 8, 11, 14, 1, 3), L(12, 9, 18, 11, 1, 2), L(12, 9, 6, 11, 1, 2), L(11, 15, 16, 22, 1, 2), L(11, 15, 6, 21, 1, 2), L(0, 7, 5, 7, 3), L(0, 12, 3, 12, 3), L(0, 17, 4, 17, 3)))
icon("camx", K)(lambda: (cam(3), X(18, 18)))
icon("camdev", B)(lambda: (cam(), EX(18, 18)))
icon("card", B)(lambda: (R(1, 7, 14, 11, 1), R(3, 9, 4, 3, 7), R(3, 14, 9, 1, 2), O(13, 12, 5, 2, 300, 420), O(13, 12, 8, 2, 300, 420)))
icon("smoke", K)(lambda: ([(D(12 + round(3 * math.sin(i / 2)), 13 - i, 2 + i // 4, 3)) for i in range(0, 11, 2)], L(8, 22, 8, 17, 1, 2), D(12, 18, 4, 1), D(15, 20, 3, 1), D(9, 20, 3, 1), D(12, 20, 2, 7)))
icon("glass", B)(lambda: (F(3, 1, 18, 22, 3), F(4, 2, 16, 20, 1), L(12, 11, 5, 4, 2), L(12, 11, 18, 5, 2), L(12, 11, 6, 18, 2), L(12, 11, 18, 17, 2), L(12, 11, 12, 20, 2), L(8, 7, 9, 14, 2), L(16, 7, 16, 14, 2), D(12, 11, 1, 4)))
icon("vape", V)(lambda: (R(1, 17, 15, 4, 1), R(16, 18, 4, 2, 3), R(3, 18, 2, 2, 6), D(18, 11, 3, 3), D(14, 8, 3, 3), D(19, 5, 3, 3), D(15, 3, 2, 3)))
icon("thermo", K)(lambda: (R(8, 1, 7, 15, 2), R(9, 2, 5, 14, 0), D(11, 18, 5, 2), D(11, 18, 4, 1), R(10, 5, 3, 12, 1), [R(17, 3 + i * 3, 3, 1, 3) for i in range(4)]))
icon("btn", A)(lambda: (D(12, 12, 11, 3), D(12, 12, 9, 0), D(12, 12, 7, 1), D(12, 12, 3, 2)))
icon("relayc", B)(lambda: (D(4, 12, 3, 1), D(20, 12, 3, 1), L(5, 11, 17, 4, 2, 2), L(12, 15, 12, 21, 3), ar(12, 15, 2, 3, 3)))
icon("sensx", K)(lambda: (R(4, 2, 14, 19, 2), D(11, 8, 3, 3), R(7, 15, 8, 1, 3), EX(18, 18)))
icon("pin", K)(lambda: (D(12, 9, 7, 1), [R(12 - round((8 - i) * .7), 14 + i, 2 * round((8 - i) * .7) + 1, 1, 1) for i in range(9)], D(12, 9, 3, 2)))
icon("rec", A)(lambda: (R(1, 5, 20, 14, 3), R(4, 8, 14, 8, 0), [R(2 + i * 3, 6, 1, 1, 0) or R(2 + i * 3, 17, 1, 1, 0) for i in range(7)], R(9, 9, 2, 6, 1), R(11, 10, 2, 4, 1), R(13, 11, 1, 2, 1), D(18, 18, 6, 0), R(17, 13, 3, 6, 1), ar(18, 22, 2, 1, 1), [R(18 - 3 + i, 18 + i, 7 - 2 * i, 1, 1) for i in range(4)]))
icon("disarm", Z)(lambda: (shield(), O(14, 8, 2, 2, 180, 360), R(9, 10, 7, 5, 2), P(12, 12, 0)))
icon("backup", B)(lambda: (R(2, 3, 18, 18, 1), R(6, 3, 10, 7, 2), R(12, 4, 2, 5, 3), R(5, 13, 12, 8, 2), R(7, 15, 8, 1, 3), R(7, 17, 8, 1, 3), OK(18, 18)))
icon("shadow", S)(lambda: (R(1, 4, 16, 6, 1), P(4, 7, 6), P(6, 7, 6), R(6, 14, 16, 6, 3), P(9, 17, 7), P(11, 17, 7), L(20, 6, 20, 11, 2), ar(20, 13, 3, 2, 0) if 0 else L(18, 9, 20, 11, 2), L(22, 9, 20, 11, 2)))
if __name__ == "__main__":
    h = "// wygenerowane przez tools/ikony_nt.py: ikony 24×24, 4 bity na piksel\n#pragma once\nstruct NtIk { const char* k; uint8_t r, g, b; uint8_t d[288]; };\nstatic const NtIk NTIK[] = {\n"
    js = []
    for k, (c, g) in I.items():
        v = [0 if q == "." else int(q) for r in g for q in r]; h += '  {"%s",%d,%d,%d,{%s}},\n' % (k, *c, ",".join(str(v[i] << 4 | v[i + 1]) for i in range(0, 576, 2))); js.append("%s:[[%d,%d,%d],'%s']" % (k, *c, "".join(r.replace(".", "0") for r in g)))
    open(os.path.join(R_, "src", "nt_ikony.h"), "w").write(h + "};\n")
    p = os.path.join(R_, "..", "sim", "index.html"); s = open(p).read(); new = "const NTIK={" + ",".join(js) + "};   // tools/ikony_nt.py\n"
    s = re.sub(r"const NTIK=\{.*\n", lambda m: new, s) if "const NTIK={" in s else s.replace("function uIcon(k,cx,cy,c,big){", new + "function uIcon(k,cx,cy,c,big){", 1); open(p, "w").write(s); print(len(I), "ikon")
