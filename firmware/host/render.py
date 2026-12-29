import subprocess, os, re
from PIL import Image
H = os.path.dirname(os.path.abspath(__file__))
def screens(): return re.findall(r'\{"(\w+)","(\w+)","([^"]+)","([^"]+)",\w+\}', open(os.path.join(H, "../src/screens.cpp")).read())
def frames(req, exe="b/host"):   # req: [(id, panele, ms)] → [Image]
    r = subprocess.run([os.path.join(H, exe)], input="\n".join(q if isinstance(q, str) else "%s %d %d" % q for q in req).encode(), capture_output=True); o, p, L = r.stdout, 0, []
    if r.returncode: print("host:", r.returncode, "klatek", len(o) // 36864, r.stderr[-300:])
    for q in req:
        if isinstance(q, str): continue   # „={json}” = zmiana ustawień, bez klatki
        n = q[1]
        k = n * 64 * 192
        if p + k > len(o): break
        L.append(Image.frombytes("RGB", (n * 64, 64), o[p:p + k])); p += k
    return L
