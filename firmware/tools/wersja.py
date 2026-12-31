# Ustawia następny numer wersji: rr.mmdd.nnn (rok, miesiąc i dzień, numer wydania w danym dniu), np. 26.1231.008.
# Numer dnia liczy z tagów na GitHubie, datę bierze z zegara w strefie Europe/Warsaw. Użycie: python tools/wersja.py
import datetime, pathlib, re, subprocess, zoneinfo
R = pathlib.Path(__file__).resolve().parent.parent
d = datetime.datetime.now(zoneinfo.ZoneInfo("Europe/Warsaw"))
tags = subprocess.run(["git", "ls-remote", "--tags", "origin"], cwd=R, capture_output=True, text=True, check=True).stdout
new = [int(x) for x in re.findall(rf"refs/tags/v{d:%y}\.{d:%m%d}\.(\d{{3}})$", tags, re.M)]
old = len(set(re.findall(rf"refs/tags/v{d:%y}\.00{d:%d%m}\.\d{{4}}\.\d{{3}}$", tags, re.M)))   # wydania z dawnym numerem rr.00ddmm.ggmm.nnn
v = f"{d:%y}.{d:%m%d}.{max(new + [old]) + 1:03d}"
a = R / "src/app.h"; was = re.search(r'FW_VERSION "([^"]+)"', a.read_text(encoding="utf-8"))[1]
for f in (a, R / "web/index.html"): f.write_text(f.read_text(encoding="utf-8").replace(was, v), encoding="utf-8")
print(v)
