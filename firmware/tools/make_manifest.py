# Tworzy deskdots.json (manifest aktualizacji) i notes.md (opis wydania z CHANGELOG.md).
# Użycie: python tools/make_manifest.py wlasciciel/repozytorium > ../out/deskdots.json
import json, re, sys, pathlib
here = pathlib.Path(__file__).resolve().parent.parent
ver = re.search(r'#define FW_VERSION "([^"]+)"', (here / "src/app.h").read_text(encoding="utf-8")).group(1)
repo = sys.argv[1] if len(sys.argv) > 1 else "OWNER/deskdots"
log = (here / "CHANGELOG.md").read_text(encoding="utf-8")
m = re.search(r"## " + re.escape(ver) + r"\n(.*?)(?=\n## |\Z)", log, re.S)
(here.parent / "out").mkdir(exist_ok=True)
(here.parent / "out" / "notes.md").write_text((m.group(1).strip() if m else "DeskDots " + ver) + "\n", encoding="utf-8")
# "ver" czytają wersje od 26.1231.008; starsze znają tylko "version" w dawnym formacie, więc dostają numer z tą samą datą
y, md, n = ver.split("."); old = f"{y}.00{md[2:]}{md[:2]}.2359.{n}"
print(json.dumps({"version": old, "ver": ver, "url": f"https://github.com/{repo}/releases/download/v{ver}/firmware.bin"}, ensure_ascii=False))
