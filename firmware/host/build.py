# Kompiluje prawdziwy kod ekranów urządzenia na komputer (b/host) albo do WebAssembly dla symulatora (b/ekrany.wasm).
# Wymaga pobranych paczek PlatformIO (najpierw zwykła kompilacja firmware), g++, a dla wasm: pip install ziglang.
import os, re, shutil, subprocess, sys, urllib.request
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__)); os.chdir(H); os.makedirs("b", exist_ok=True); core = os.path.expanduser("~/.platformio/packages/framework-arduinoespressif32/cores/esp32")
for f in ("WString.h", "WString.cpp"): shutil.copy(os.path.join(core, f), "b/" + f)
for f in ("qrcodegen.c", "qrcodegen.h"):   # kody QR: Project Nayuki, MIT
    if not os.path.exists("b/" + f): urllib.request.urlretrieve("https://raw.githubusercontent.com/nayuki/QR-Code-generator/v1.8.0/c/" + f, "b/" + f)
L = open("../src/ical.cpp").read().split("\n"); keep = [l for l in L if re.match(r"(static RGB kalCol|uint8_t calIcon|const char\* calIconId|void kIcon|enum \{ KAL_N|static const int KAL_N|constexpr int KAL_N)", l)]
i = next(n for n, l in enumerate(L) if l.startswith("static String foldK")); keep.insert(0, "\n".join(L[i:i + 2]) if L[i].rstrip().endswith("обрез") or not L[i].rstrip().endswith("}") else L[i])
open("b/bity.inc", "w").write("const char* trashCode(int i) { return TRC[i < 8 ? i : 0]; }\nstatic void strlcpy_(char* d, const char* s, size_t n) { strncpy(d, s, n - 1); d[n - 1] = 0; }\n" + "\n".join(keep) + "\n")
wasm = "wasm" in sys.argv; aj = "../.pio/libdeps/matrixportal_s3/ArduinoJson/src"
fl = ["-std=gnu++2b", "-w", "-fpermissive", "-DARDUINO=10819", "-DESP32", "-DHOST", "-DARDUINOJSON_ENABLE_PROGMEM=0", "-DARDUINOJSON_ENABLE_ARDUINO_STREAM=0", "-DARDUINOJSON_ENABLE_ARDUINO_PRINT=0", "-Ishim", "-Ib", "-I../src", "-I" + aj]
cc = [sys.executable, "-m", "ziglang", "c++", "-target", "wasm32-wasi", "-Oz", "-fno-exceptions", "-Wno-c++11-narrowing", "-ferror-limit=60"] if wasm else ["g++", "-O1"]; d = "b/w" if wasm else "b/n"; os.makedirs(d, exist_ok=True)
src = ["b/WString.cpp", "../src/gfx.cpp", "../src/screens.cpp", "../src/standby.cpp", "demo.cpp", "wasm.cpp" if wasm else "main.cpp"]
def one(f):
    o = f"{d}/{os.path.basename(f)}.o"; r = subprocess.run(cc + fl + ["-c", f, "-o", o], capture_output=True, text=True)
    if r.returncode: print("\n".join(l[:240] for l in r.stderr.split("\n") if "error" in l)[:3000]); sys.exit(1)
    return o
with ThreadPoolExecutor(6) as ex: O = list(ex.map(one, src))
c = [sys.executable, "-m", "ziglang", "cc", "-target", "wasm32-wasi", "-Oz"] if wasm else ["gcc", "-O1"]; subprocess.run(c + ["-c", "b/qrcodegen.c", "-o", d + "/qr.o"], check=True)
out = "b/ekrany.wasm" if wasm else "b/host"; r = subprocess.run(cc + O + [d + "/qr.o", "-o", out] + (["-mexec-model=reactor", "-s", "-Wl," + ",".join("--export=" + e for e in "init buf put setcfg run cur curwx pv note act park".split())] if wasm else []), capture_output=True, text=True)
if r.returncode: print("\n".join(sorted(set(re.findall(r"undefined.*|multiple.*", r.stderr))))[:3000] or r.stderr[:2000]); sys.exit(1)
print(out, os.path.getsize(out) // 1024, "KB")
