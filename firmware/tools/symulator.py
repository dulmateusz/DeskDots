# Składa sim/index.html: strona (sim/szablon.html) + program ekranów urządzenia skompilowany do WebAssembly + lista ekranów z firmware.
# python3 tools/symulator.py  (potrzebne: pip install ziglang)
import base64, gzip, json, os, re, subprocess, sys
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.join(R, "host")); from render import screens
subprocess.run([sys.executable, os.path.join(R, "host", "build.py"), "wasm"], check=True)
src = open(os.path.join(R, "src", "screens.cpp")).read(); G = re.findall(r'\{"(\w+)","([^"]+)","([^"]+)"\}', re.search(r"GROUPS\[\] = \{(.*?)\};", src)[1])
cat = {"groups": [dict(id=a, pl=b, en=c, gar=a == "gar") for a, b, c in G], "screens": [dict(id=a, g=g, pl=p, en=e) for a, g, p, e in screens()]}
ver = re.search(r'FW_VERSION "([^"]+)"', open(os.path.join(R, "src", "app.h")).read())[1]
w = base64.b64encode(gzip.compress(open(os.path.join(R, "host", "b", "ekrany.wasm"), "rb").read(), 9)).decode()
t = open(os.path.join(R, "..", "sim", "szablon.html")).read().replace("/*KATALOG*/null", json.dumps(cat, ensure_ascii=False)).replace("/*WASM*/", w).replace("/*WERSJA*/", ver)
o = os.path.join(R, "..", "sim", "index.html"); open(o, "w").write(t); print("sim/index.html", os.path.getsize(o) // 1024, "KB,", len(cat["screens"]), "ekranów")
