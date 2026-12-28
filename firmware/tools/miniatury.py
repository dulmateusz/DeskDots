# DeskDots: miniatury ekranów do panelu (web/th1.webp, th2.webp, th3.webp) robione z symulatora z przykładowymi danymi.
# Uruchamiać po dodaniu ekranów: python3 tools/miniatury.py  (wymaga: playwright, Pillow, Chrome)
import json, os, re, subprocess, time
from PIL import Image
from playwright.sync_api import sync_playwright
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); COLS = 8
src = open(os.path.join(R, "..", "sim", "index.html")).read()
fw = "".join(open(os.path.join(R, "src", f)).read() for f in ("screens.cpp",))
dev = re.findall(r'\{"(\w+)","\w+","[^"]+","[^"]+",\w+\}', fw)
extra = r"""
ITEM.d_wk={id:'d_wk',fn(){info('TYDZIEŃ',GRY,icCal,'53',WHT,'Z 53',GRY,'PONIEDZIAŁEK',DIM,1)}};
ITEM.w_multi={id:'w_multi',fn(){const Q=[['GDYNIA','cloud','4°','1/5'],['ZAKOPANE','snow','-6°','-11/-3'],['LIZBONA','sun','17°','11/18']],cw=S.n==1?64:64;for(let i=0;i<S.n;i++){const q=Q[i],c=i*cw+32;if(i)for(let y=4;y<60;y+=2)px(i*cw,y,DIM);text3C(q[0],c,3,GRY);wxIcon(q[1],c,20,1);textC(q[2],c,32,2,q[2][0]=='-'?[170,215,255]:[255,200,120]);text3C(q[3],c,55,GRY)}}};
"""
qr = open(os.environ.get("QRJS", "/tmp/q/np/package/qrcode.js")).read()   # npm: qrcode-generator 1.4.4
hook = extra + "window.__ids=Object.keys(ITEM);window.__th=(id,n)=>{S.n=n;S.scr=id;S.theme='none';S.tr='none';S.gar=id[0]=='g'&&id[1]=='_';S.lang='pl';snow=[];for(const k in VCC)delete VCC[k];let best=null,bl=-1;for(let i=0;i<14;i++){window.__now=1798453800000+i*730;S.n=n;S.scr=id;render();let l=0;for(let j=0;j<buf.length;j+=3)if(buf[j]+buf[j+1]+buf[j+2]>60)l++;if(l>bl*1.02){bl=l;best=Array.from(buf)}}return best};\n"
a = "(function loop(now)"; assert src.count(a) == 1
page = src.replace(a, hook + a)
clock = "window.__now=1798453800000;(()=>{const D=Date;window.Date=class extends D{constructor(...a){a.length?super(...a):super(window.__now)}static now(){return window.__now}}})()"
idx = open(os.path.join(R, "web", "index.html")).read(); i = idx.index("const NTF=[") + 10; NTF = idx[i:idx.index("\n", idx.index("]]]];" if "]]]];" in idx[i:i+40000] else "\n];", i))].rstrip(";")
hook = hook.replace("window.__th=", "window.__ntA=null;window.__th=").replace("S.n=n;S.scr=id;render();", "S.n=n;S.scr=id;if(window.__ntA)UNI.alert=window.__ntA;render();")
page = src.replace(a, hook + a)
with sync_playwright() as p:
    b = p.chromium.launch(executable_path=os.environ.get("CHROME", "/usr/bin/google-chrome"), args=["--no-sandbox"]); g = b.new_context(timezone_id="Europe/Warsaw").new_page()
    g.add_init_script(clock); g.route("http://sim/", lambda r: r.fulfill(body=page, content_type="text/html")); g.route("**/*", lambda r: r.fallback() if r.request.url == "http://sim/" else r.fulfill(body=qr, content_type="text/javascript") if "qrcode" in r.request.url else r.abort())
    g.goto("http://sim/"); g.wait_for_timeout(1200); ids = g.evaluate("__ids"); print("symulator:", len(ids), "urządzenie:", len(dev), "bez miniatury:", [i for i in dev if i not in ids])
    nt = g.evaluate("(" + NTF + ").flatMap(g=>g[4].map(a=>[g[0]+'.'+a[0],{k:a[1],title:a[4],text:a[5],src:g[3],time:'12:30',c:a[0]=='rain'?[50,180,255]:undefined}]))"); print("powiadomienia:", len(nt)); nr = (len(nt) + COLS - 1) // COLS
    with open(os.path.join(R, "src", "nt_kinds.h"), "w") as f: f.write("// wygenerowane przez tools/miniatury.py z listy powiadomień w panelu: rodzaj, grafika\n#pragma once\nstatic const char* const NTK[][2] = {\n" + "".join('  {"%s","%s"},\n' % (k, a["k"]) for k, a in nt) + "};\n")
    for n in (1, 2, 3):
        w = 64 * n; S = Image.new("RGB", (w * COLS, 64 * nr))
        for i, (k, al) in enumerate(nt): g.evaluate("a=>{window.__ntA=a}", al); S.paste(Image.frombytes("RGB", (w, 64), bytes(min(255, max(0, int(v))) for v in g.evaluate("n=>__th('u_alert',n)", n))), (i % COLS * w, i // COLS * 64))
        f = os.path.join(R, "web", f"nt{n}.webp"); S.save(f, lossless=True, quality=100, method=6); print(f"nt{n}.webp", os.path.getsize(f) // 1024, "KB")
    g.evaluate("()=>{window.__ntA=null}")
    rows = (len(ids) + COLS - 1) // COLS
    for n in (1, 2, 3):
        w = 64 * n; S = Image.new("RGB", (w * COLS, 64 * rows))
        for i, k in enumerate(ids): S.paste(Image.frombytes("RGB", (w, 64), bytes(min(255, max(0, int(v))) for v in g.evaluate("([i,n])=>__th(i,n)", [k, n]))), (i % COLS * w, i // COLS * 64))
        f = os.path.join(R, "web", f"th{n}.webp"); S.save(f, lossless=True, quality=100, method=6); print(f"th{n}.webp", os.path.getsize(f) // 1024, "KB")
h = os.path.join(R, "web", "index.html"); s = open(h).read(); s = re.sub(r"const THI='[^']*'", "const THI='" + " ".join(ids) + "'", s); s = re.sub(r"const NTI='[^']*'", "const NTI='" + " ".join(k for k, _ in nt) + "'", s); open(h, "w").write(s)
import hashlib   # nowe obrazki = nowy adres, inaczej przeglądarka pokazuje stare z pamięci
h = hashlib.md5(b"".join(open(os.path.join(R, "web", f"{a}{n}.webp"), "rb").read() for a in ("th", "nt") for n in (1, 2, 3))).hexdigest()[:8]
P = os.path.join(R, "web", "index.html"); s = open(P).read(); s, k = re.subn(r"const THV='[^']*'", f"const THV='{h}'", s); assert k == 1; open(P, "w").write(s); print("THV", h)
