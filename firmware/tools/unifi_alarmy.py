# DeskDots: lista triggerów UniFi Alarm Managera (tools/unifi_alarmy.txt) → powiadomienia w panelu i tabela w urządzeniu.
# Wiersz: id|ikona|nazwa pl|nazwa triggera w UniFi|napis pl|napis en|przykład pl|przykład en|ważne. Potem uruchomić tools/miniatury.py.
import os, re, json
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); G = []; sub = None; EN = {}
for l in open(os.path.join(R, "tools", "unifi_alarmy.txt")).read().split("\n"):
    if not l: continue
    p = l[1:].split("|") if l[0] in "@#" else l.split("|")
    if l[0] == "@": G.append([*p, []]); sub = None
    elif l[0] == "#": sub = [p[0], p[-1]]
    else: assert len(p) == 9, l; G[-1][4].append([p[0], p[1], p[2], p[3], p[4], p[6], int(p[8])] + ([sub] if sub else [])); EN[p[4]] = p[5]; EN[p[6]] = p[7]
ids = [g[0] for g in G]; J = lambda x: json.dumps(x, ensure_ascii=False, separators=(",", ":"))
P = os.path.join(R, "web", "index.html"); s = open(P).read()
L = s.split("\n"); a = L.index("const NTF=["); out = []; done = False
for i, l in enumerate(L):
    m = re.match(r"\s*\[['\"](\w+)['\"],['\"]", l) if i > a else None
    if m and i < a + 40 and (m[1] in ("net", "protect", "access") or m[1] in ids):
        if not done: out += [" " + J(g) + "," for g in G]; done = True
        continue
    if l.startswith("Object.assign(NTF_EN,"): continue
    out.append(l)
    if l.startswith("const NTF_EN="): out.append("Object.assign(NTF_EN," + J(EN) + ");   // tools/unifi_alarmy.py")
assert done; open(P, "w").write("\n".join(out))
h = "// wygenerowane przez tools/unifi_alarmy.py: powiadomienie, napis pl, napis en, ważne\n#pragma once\nstruct NtU { const char *k, *pl, *en; bool imp; };\nstatic const NtU NTU[] = {\n"
for g in G:
    for x in g[4]: h += '  {"%s.%s","%s","%s",%d},\n' % (g[0], x[0], x[4], EN[x[4]], x[6])
open(os.path.join(R, "src", "nt_unifi.h"), "w").write(h + "};\n"); print(sum(len(g[4]) for g in G), "powiadomień w", len(G), "grupach")
