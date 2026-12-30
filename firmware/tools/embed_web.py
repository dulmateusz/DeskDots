# DeskDots: pakuje web/index.html (gzip) do src/web_index.h, zeby panel WWW byl w jednym pliku firmware.
import gzip, hashlib, os, re, subprocess
Import("env")
root = env.subst("$PROJECT_DIR")
src = os.path.join(root, "web", "index.html")
dst = os.path.join(root, "src", "web_index.h")
web = open(src, "rb").read()
if not re.search(rb"^#define DEV_MODE", open(os.path.join(root, "src", "app.h"), "rb").read(), re.M):   # bez trybu deweloperskiego jego część panelu nie wchodzi do oprogramowania
    web = re.sub(rb"/\*<dev>\*/.*?/\*</dev>\*/", b"", web, flags=re.S)
# mniejszy panel: bez komentarzy i z krótkimi nazwami (terser, clean-css), potem dokładniejszy gzip (zopfli). Brak narzędzi = zwykły gzip.
def shrink(web):
    M = os.path.join(root, "tools", "min"); D = os.path.join(root, ".pio", "min"); os.makedirs(D, exist_ok=True); key = hashlib.md5(web + b"v1").hexdigest(); out = os.path.join(D, key + ".gz")
    if os.path.exists(out): return open(out, "rb").read()
    if not os.path.isdir(os.path.join(M, "node_modules", "terser")): return gzip.compress(web, 9)
    js = """const fs=require('fs'),T=require('terser'),C=require('clean-css');(async()=>{let s=fs.readFileSync(process.argv[1],'utf8'),o='',i=0;for(const m of s.matchAll(/<script([^>]*)>([\\s\\S]*?)<\\/script>/g)){if(/src=/.test(m[1])||!m[2].trim())continue;const r=await T.minify(m[2],{compress:{passes:2},mangle:true,module:/module/.test(m[1]),format:{comments:false}});o+=s.slice(i,m.index)+'<script'+m[1]+'>'+r.code+'</script>';i=m.index+m[0].length}s=o+s.slice(i);s=s.replace(/<style>([\\s\\S]*?)<\\/style>/g,(q,c)=>'<style>'+new C({level:1}).minify(c).styles+'</style>');fs.writeFileSync(process.argv[2],s)})().catch(e=>{console.error(e);process.exit(1)})"""
    a, b = os.path.join(D, "in.html"), os.path.join(D, "out.html"); open(a, "wb").write(web); subprocess.run(["node", "-e", js, a, b], cwd=M, check=True); m = open(b, "rb").read()
    try: import zopfli.gzip; z = zopfli.gzip.compress(m, numiterations=30)
    except ImportError: z = gzip.compress(m, 9)
    open(out, "wb").write(z); return z
data = shrink(web)
with open(dst, "w") as f:
    f.write("// wygenerowane automatycznie z web/index.html\n#pragma once\n#include <Arduino.h>\n")
    f.write("const size_t WEB_INDEX_GZ_LEN = %d;\nconst uint8_t WEB_INDEX_GZ[] PROGMEM = {" % len(data))
    f.write(",".join(str(b) for b in data))
    f.write("};\n")
with open(os.path.join(root, "src", "web_thumbs.h"), "w") as f:   # miniatury ekranow (tools/miniatury.py)
    f.write("// wygenerowane automatycznie z web/th*.webp\n#pragma once\n#include <Arduino.h>\n")
    for p in ("th", "nt"):
        for n in (3,):   # dla 1 i 2 paneli przeglądarka bierze miniatury z GitHuba
            b = open(os.path.join(root, "web", "%s%d.webp" % (p, n)), "rb").read(); v = (p + str(n)).upper()
            f.write("const size_t %s_LEN = %d;\nconst uint8_t %s[] PROGMEM = {" % (v, len(b), v) + ",".join(map(str, b)) + "};\n")
    b = open(os.path.join(root, "web", "dt.webp"), "rb").read(); f.write("const size_t DT_LEN = %d;\nconst uint8_t DTW[] PROGMEM = {" % len(b) + ",".join(map(str, b)) + "};\n")
with open(os.path.join(root, "src", "web_thumbs.h"), "a") as f:   # ikona na ekran początkowy telefonu
    b = open(os.path.join(root, "web", "ikona180.png"), "rb").read(); f.write("const size_t IKONA_LEN = %d;\nconst uint8_t IKONA[] PROGMEM = {" % len(b) + ",".join(map(str, b)) + "};\n")
print("DeskDots: panel WWW %d B (gzip)" % len(data))
