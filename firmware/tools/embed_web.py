# DeskDots: pakuje web/index.html (gzip) do src/web_index.h, zeby panel WWW byl w jednym pliku firmware.
import gzip, os
Import("env")
root = env.subst("$PROJECT_DIR")
src = os.path.join(root, "web", "index.html")
dst = os.path.join(root, "src", "web_index.h")
data = gzip.compress(open(src, "rb").read(), 9)
with open(dst, "w") as f:
    f.write("// wygenerowane automatycznie z web/index.html\n#pragma once\n#include <Arduino.h>\n")
    f.write("const size_t WEB_INDEX_GZ_LEN = %d;\nconst uint8_t WEB_INDEX_GZ[] PROGMEM = {" % len(data))
    f.write(",".join(str(b) for b in data))
    f.write("};\n")
with open(os.path.join(root, "src", "web_thumbs.h"), "w") as f:   # miniatury ekranow (tools/miniatury.py)
    f.write("// wygenerowane automatycznie z web/th*.webp\n#pragma once\n#include <Arduino.h>\n")
    for n in (1, 2, 3):
        b = open(os.path.join(root, "web", "th%d.webp" % n), "rb").read(); f.write("const size_t TH%d_LEN = %d;\nconst uint8_t TH%d[] PROGMEM = {" % (n, len(b), n) + ",".join(map(str, b)) + "};\n")
print("DeskDots: panel WWW %d B (gzip)" % len(data))
