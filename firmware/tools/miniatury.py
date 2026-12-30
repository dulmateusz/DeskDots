# DeskDots: miniatury ekranów i powiadomień do panelu – rysuje je prawdziwy kod urządzenia (host/), więc zawsze zgadzają się z matrycą.
# python3 tools/miniatury.py  (potrzebne: g++, node, Pillow; najpierw zwykła kompilacja firmware)
import hashlib, json, os, re, subprocess, sys
from PIL import Image
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); W = os.path.join(R, "web"); COLS = 8
sys.path.insert(0, os.path.join(R, "host")); from render import screens, frames
P = os.path.join(W, "index.html"); idx = open(P).read(); i = idx.index("const NTF=[") + 10; end = idx.index("\nconst UNG=", i); ntf = idx[i:end].rstrip().rstrip(";")
nt = json.loads(subprocess.run(["node", "-e", "console.log(JSON.stringify((" + ntf + ").flatMap(g=>g[4].map(a=>[g[0]+'.'+a[0],a[1],a[4],a[5],g[3]]))))"], capture_output=True, text=True, check=True).stdout)
with open(os.path.join(R, "src", "nt_kinds.h"), "w") as f: f.write("// wygenerowane przez tools/miniatury.py z listy powiadomień w panelu: rodzaj, grafika\n#pragma once\nstatic const char* const NTK[][2] = {\n" + "".join('  {"%s","%s"},\n' % (k, g) for k, g, *_ in nt) + "};\n")
subprocess.run([sys.executable, os.path.join(R, "host", "build.py")], check=True)
def sheet(im, n, name):
    w = 64 * n; S = Image.new("RGB", (w * COLS, 64 * -(-len(im) // COLS)))
    for i, f in enumerate(im): S.paste(f, (i % COLS * w, i // COLS * 64))
    S = S.point(lambda v: round(v / 17) * 17 if v > 42 else v // 3 * 3)   # 16 poziomów na kanał: przejścia tonalne nie zajmują pół pamięci programu
    p = os.path.join(W, name); S.save(p, lossless=True, quality=100, method=6); print(name, len(im), os.path.getsize(p) // 1024, "KB")
lit = lambda f: sum(1 for p in f.convert("L").getdata() if p > 40)
ids = [s[0] for s in screens() if s[1] != "gar"]
BOOT = ["dots", "logo", "wave", "plain", "scan", "fade"]   # wygląd ekranu startowego: osobna miniatura każdego, w trakcie animacji
j0 = idx.index("const NTF_EN="); js = "\n".join(re.findall(r"(?:const NTF_EN=|Object\.assign\(NTF_EN,).*", idx[j0:]))
EN = json.loads(subprocess.run(["node", "-e", js + ";console.log(JSON.stringify(NTF_EN))"], capture_output=True, text=True, check=True).stdout)
# kafelki dashboardów do edytora: 12 w rzędzie, komórka 62×95 (duży 62×64, pod nim mały 62×31)
i = idx.index("const DWL=[") + 10; dwl = idx[i:idx.index("\nconst DWF=", i)].rstrip().rstrip(";")
tk = json.loads(subprocess.run(["node", "-e", "console.log(JSON.stringify((" + dwl + ").flatMap(g=>g[2].map(x=>x[0]))))"], capture_output=True, text=True, check=True).stdout)
for L, X in (("pl", ""), ("en", "e")):   # polskie i angielskie; angielskie panel bierze z GitHuba, nie zajmują pamięci urządzenia
    tr = lambda x: EN.get(x, x) if L == "en" else x
    for n in (1, 2, 3):
        K = 8; q = ["=" + json.dumps(dict(dur=100, lang=L))]   # z ośmiu chwil wybieramy pierwszą, na której widać wyraźnie najwięcej (mruganie, animacje, przewijanie)
        for i, s in enumerate(ids):
            q += [(s, n, 60000 + i * 40)] * 2 + [(s, n, 60200 + i * 40 + j * (1300 if s in ("t_code", "t_life", "t_eq", "t_night", "t_snow") else 733)) for j in range(K)]
        F = frames(q); assert len(F) == len(q) - 1; out = []
        # ekrany z kilkoma stronami albo wykresem, który dopiero się zbiera: szukamy pełnej próbki w dłuższym czasie
        more = {}
        for k, st, cnt in (("t_plroute", 9000, 14), ("o_list", 30000, 14), ("s_rssi", 5000, 60), ("s_pingg", 5000, 60)):
            if k in ids: G = frames([q[0]] + [(k, n, 400000 + j * st) for j in range(cnt)] + [(k, n, 400000 + cnt * st + 300)]); g = G[-14:] if k.startswith("s_") else G; more[ids.index(k)] = max(g, key=lit)
        for i in range(len(ids)):
            c = F[i * (K + 2) + 2:(i + 1) * (K + 2)]; v = [lit(x) for x in c]; out.append(more.get(i) or c[next(j for j in range(K) if v[j] >= max(v) * .985)])
        for b, k in enumerate(BOOT): out.append(frames(["=" + json.dumps(dict(boot=k, lang=L))] + [("s_boot", n, 90000 + j * 400) for j in range({'plain': 3, 'fade': 8}.get(k, 5))])[-1])
        sheet(out, n, f"th{n}{X}.webp")
        LG = "=" + json.dumps(dict(lang=L)); q = [("!" + json.dumps(dict(kind=k, title=tr(t), text=tr(a), src=tr(s)), ensure_ascii=False), n, 10000000 + i * 20000) for i, (k, g, t, a, s) in enumerate(nt)]; F = frames([LG] + q); assert len(F) == len(q)
        for i, x in enumerate(nt):   # drzwi: miniatura po zakończonym ruchu skrzydła
            if x[1].startswith("door"): F[i] = frames([LG, q[i], ("n_alert", n, q[i][2] + 1600)])[-1]
        sheet(F, n, f"nt{n}{X}.webp")
    D = Image.new("RGB", (62 * 12, 95 * -(-len(tk) // 12))); q = []
    for lay, k in (("3", 3), ("6", 6)):
        for a in range(0, len(tk), k): c = "=" + json.dumps(dict(dashL=lay, dashW=",".join((tk[a:a + k] + ["-"] * k)[:k]))); q += [c, ("x_custom", 3, 200000 + a * 400), ("x_custom", 3, 201000 + a * 400)]
    F = frames(["=" + json.dumps(dict(lang=L))] + q)[1::2]; B, S6 = F[:-(-len(tk) // 3)], F[-(-len(tk) // 3):]
    for a in range(len(tk)):
        x, y = a % 12 * 62, a // 12 * 95; f = B[a // 3]; c = a % 3 * 64 + 1; D.paste(f.crop((c, 0, c + 62, 64)), (x, y)); f = S6[a // 6]; c = a % 6 // 2 * 64 + 1; r = a % 2 * 33; D.paste(f.crop((c, r, c + 62, r + 31)), (x, y + 64))
    p = os.path.join(W, f"dt{X}.webp"); D = D.point(lambda v: round(v / 17) * 17 if v > 42 else v // 3 * 3); D.save(p, lossless=True, quality=100, method=6); print(f"dt{X}.webp", len(tk), os.path.getsize(p) // 1024, "KB")
h = hashlib.md5(b"".join(open(os.path.join(W, f), "rb").read() for f in sorted(os.listdir(W)) if re.match(r"(th|nt|dt)\d?e?\.webp$", f))).hexdigest()[:8]
s = open(P).read()
for k, v in (("THI", " ".join(ids + ["boot_" + b for b in BOOT])), ("NTI", " ".join(k for k, *_ in nt)), ("THV", h)): s, c = re.subn(rf"const {k}='[^']*'", f"const {k}='{v}'", s); assert c == 1, k
open(P, "w").write(s); print("ekrany:", len(ids), "powiadomienia:", len(nt), "THV", h)
