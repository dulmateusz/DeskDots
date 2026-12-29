# Przepisuje ekrany samolotów z firmware (src/screens_plane.inc) na JavaScript symulatora – jedna grafika w obu miejscach.
# Uruchamiać po zmianie ekranów samolotów: python3 tools/samoloty_js.py
import os, re
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); src = open(os.path.join(R, "src", "screens_plane.inc")).read(); f = os.path.join(R, "..", "sim", "index.html")
tab = lambda n: "[" + ",".join("[" + r + "]" for r in re.findall(r'\{((?:"[^"]*",)+(?:\d+|\{[\d,]+\},\{[\d,]+\}))\}', src[src.index("%s[] = {" % n):src.index("}};", src.index("%s[] = {" % n)) + 2])).replace("{", "[").replace("}", "]") + "]"
ns = open(os.path.join(R, "src", "screens_ntsens.inc")).read(); sys_ = open(os.path.join(R, "src", "screens_ntsys.inc")).read(); nst = lambda n: re.search(re.escape(n) + r" = \{(.*?)\};\n", ns + sys_, re.S)[1].replace("{", "[").replace("}", "]")
body = "".join(re.findall(r"//JS\+\n(.*?)(?=//JS-|\Z)", src + "\n//JS-\n" + ns + "\n//JS-\n" + sys_, re.S))
strs = []; hide = lambda m: (strs.append(m[0]), "\x01%d\x02" % (len(strs) - 1))[1]
s = re.sub(r"/\*.*?\*/", "", body, flags=re.S); s = re.sub(r'"(?:[^"\\]|\\.)*"', hide, s); s = re.sub(r"'(.)'", hide, s); s = re.sub(r"//[^\n]*", "", s)
s = s.replace("static const char* cdir", "")
s = re.sub(r"RGB\{([^{}]*)\}", r"[\1]", s); s = re.sub(r"\(uint8_t\)", "", s)
TY = r"(?:const )?(?:static )?(?:struct )?(?:int|float|bool|String|RGB|char|Plane|PlT|AlT|PlMove|auto|NsD|SyD|uint32_t|struct tm)\b ?[*&]?"
s = re.sub(r"^static " + TY + r" ?(\w+)\(([^)]*)\) ?\{", lambda m: "function " + m[1] + "(" + ",".join(re.sub(r".*[ *&](\w+)$", r"\1", a.strip()) for a in m[2].split(",") if a.strip()) + "){", s, flags=re.M)
s = re.sub(r"^static void (\w+)\(([^)]*)\) ?\{", lambda m: "function " + m[1] + "(" + ",".join(re.sub(r".*[ *&](\w+)$", r"\1", a.strip()) for a in m[2].split(",") if a.strip()) + "){", s, flags=re.M)
s = re.sub(r"for \((?:auto|const char\*)\s?&? ?(\w+) : (\w+)\)", r"for (const \1 of \2)", s)
# struktury z tablicami: struct C { typ a; typ b; } Q[n] = {{..},{..}};
def st(m): names = re.findall(r"(\w+);", m[1]); return "let %s = \x03%s\x04" % (m[2], ",".join(names))
s = re.sub(r"struct C \{([^{}]*)\} (\w+)\[\d+\] = ", st, s); out = ""; i = 0
while True:
    j = s.find("\x03", i)
    if j < 0: out += s[i:]; break
    k = s.index("\x04", j); names = s[j + 1:k].split(","); e = s.index("};", k); blk = s[k + 1:e + 1]; rows = re.findall(r"\{((?:[^{}]|\{[^{}]*\})*)\}", blk[1:-1]); r2 = []
    for r in rows:
        p = []; d = 0; c = ""
        for ch in r:
            if ch in "([": d += 1
            if ch in ")]": d -= 1
            if ch == "," and not d: p.append(c); c = ""
            else: c += ch
        p.append(c); r2.append("{" + ",".join(f"{n}:{v.strip()}" for n, v in zip(names, p)) + "}")
    out += s[i:j] + "[" + ",".join(r2) + "]"; i = e + 1
s = out
s = re.sub(r"\b(?:const )?(?:const char|int|float|RGB|String)\*? (\w+)\[\d*\] = \{([^{}]*)\}", r"let \1 = [\2]", s)
s = re.sub(r"struct tm (\w+);", r"let \1;", s); s = re.sub(r"localtime_r\(&(\S+), &(\w+)\)", r"\2 = tmJ(\1)", s)
s = re.sub(r"(?<![\w.])(?:const )?(?:const char\*|int|float|bool|String|RGB|auto|NsD|SyD|Plane|PlMove|PlT\*|AlT\*|const PlT\*|const AlT\*)\s?&? ?(?=\w+\s*(?:=(?!=)|,|;))(?=\w)", "let ", s)
s = re.sub(r"\((?:int|float)\) ?(?=lroundf)", "", s); s = re.sub(r"\(int\)(\w+(?:\.\w+)*(?:\[[^\]]*\])?(?:\.length\(\))?)", r"Math.trunc(\1)", s); s = re.sub(r"\(int\)\(", "Math.trunc(", s); s = re.sub(r"\(float\)", "", s)
for a, b in (("lroundf", "Math.round"), ("sinf", "Math.sin"), ("cosf", "Math.cos"), ("atan2f", "Math.atan2"), ("sqrtf", "Math.sqrt"), ("fabsf", "Math.abs"), ("fmodf", "FM"), ("abs", "Math.abs"), ("min", "Math.min"), ("max", "Math.max"), ("constrain", "cl"), ("millis", "plNow"), ("nullptr", "null"), ("PI", "Math.PI")): s = re.sub(r"(?<![\w.])%s\b" % a, b, s)
s = s.replace(".length()", ".length").replace("->", ".").replace("String(", "Str("); s = re.sub(r"(?<=[\d.])f\b", "", s); s = re.sub(r"(?<![\w.])\.(\d)", r"0.\1", s); s = s.replace(" == ", "==").replace("eF = true", "plE = 1")
s = re.sub(r"(?<!\w)T\(", "TPL(", s)
s = re.sub(r"\bplane\(", "planeI(", s); s = re.sub(r"\bdots\(", "plDots(", s); s = re.sub(r"\btw\(", "twP(", s); s = re.sub(r"\btext3\(", "t3P(", s); s = re.sub(r"\btext\(", "t1P(", s)
s = s.replace("now.tm_hour", "new Date().getHours()").replace("now.tm_min", "new Date().getMinutes()")
s = re.sub(r"\x01(\d+)\x02", lambda m: strs[int(m[1])], s); s = re.sub(r"\n\s*\n", "\n", s)
head = "/*SAMOLOTY*/ // wygenerowane przez firmware/tools/samoloty_js.py – poprawiać w firmware/src/screens_plane.inc\nconst PLT=" + tab("PLT") + ".map(a=>({c:a[0],n:a[1],s:a[2]})),ALT=" + tab("ALT") + ".map(q=>({c:q[0],i:q[1],n:q[2],a:q[3],b:q[4]}));\n" + r"""
let plE=0,plT0=0;const AptG={c:'GDN',n:'GDAŃSK',la:54.3776,lo:18.4662,el:149,rw:11},apt=AptG,metar={ok:true,wd:260,ws:9,wg:14,vis:10000,ceil:640,t:3,q:1009,get at(){return t}};
const planes=(()=>{const M=(cs,type,reg,fr,to,c1,c2,al,alt,spd,trk,vs,dist,brg,prog,togo,adist,st)=>{const p={cs,type,reg,fr,to,route:fr?`${fr}-${to}|${c1} - ${c2}|${al}`:'',alt,spd,trk,vs,dist,brg,prog,togo,adist,st,tx:[],ty:[],tn:0},b=brg*Math.PI/180,h=trk*Math.PI/180;for(let i=5;i>0;i--){p.tx.push(Math.sin(b)*dist-Math.sin(h)*i*2.4);p.ty.push(Math.cos(b)*dist-Math.cos(h)*i*2.4)}p.tn=5;return p};
  const P=[M('FIN9KA','E190','OH-LKP','HEL','GDN','HELSINKI','GDAŃSK','FINNAIR',2130,482,205,-71,9.4,18,.96,31,31,'a'),M('LOT3PL','E195','SP-LNB','GDN','WAW','GDAŃSK','WARSZAWA','LOT',3120,520,150,86,16.2,196,.12,262,24,'d'),M('WZZ6943','A21N','HA-LVK','','','','','',11280,842,250,0,21.8,290,-1,-1,60,''),M('RYR4NJ','B738','SP-RSK','STN','GDN','LONDYN','GDAŃSK','RYANAIR',780,290,110,-38,24.5,214,.99,8,8,'f'),M('SAS756','AT76','ES-ATH','CPH','GDN','KOPENHAGA','GDAŃSK','SAS',4270,480,112,-52,33.1,300,.8,64,52,'a'),M('DLH2KC','A20N','D-AINK','FRA','RIX','FRANKFURT','RYGA','LUFTHANSA',10970,871,48,0,37.6,150,.7,350,66,'')];
  const n=Math.floor(Date.now()/1000);return{ok:true,n:6,p:P,an:4,ap:[P[3],P[1],P[0],P[4]],today:144,mvA:23,mvD:21,hr:[1,0,0,1,2,6,9,8,7,9,11,12,10,9,8,7,9,11,8,6,4,3,2,1],rc:['','',''],rv:[0,0,0],ln:2,lg:[{cs:'WZZ1TG',rt:'LTN',arr:true,at:n-420},{cs:'RYR7PA',rt:'DUB',arr:false,at:n-1500}],get at(){return Math.floor(t/15000)*15000}}})();
const Str=v=>v===true?'1':String(v),TPL=(a,b)=>S.lang=='en'?b:a,ID=(a,b)=>Math.trunc(a/b),FM=(a,b)=>a%b,plNow=()=>t,tmJ=q=>{const d=new Date(q*1000);return{tm_hour:d.getHours(),tm_min:d.getMinutes()}},twP=(s,k)=>[...s].length*6*k-k,t3P=(s,x,y,c)=>text3(s,Math.trunc(x),y,c),t1P=(s,x,y,k,c)=>text(s,Math.trunc(x),y,k,c),mixc=(a,b,f)=>[0,1,2].map(i=>a[i]+(b[i]-a[i])*f),SOFTP=[110,110,118];
const nf=(v,d)=>{const s=Math.abs(v).toFixed(d).split('.');return(v<0?'-':'')+s[0].replace(/\B(?=(\d{3})+$)/g,' ')+(d?(S.lang=='en'?'.':',')+s[1]:'')},pad2=v=>String(v).padStart(2,'0'),plRad=()=>40,plNum=()=>Math.min(planes.n,S.plNum||3),plP=()=>{plT0=0;return planes.p[Math.floor(t/8000)%plNum()]},plPg=n=>Math.floor((t%8000)/(8000/n))%n,plPips=()=>{const n=plNum();if(n>1)for(let i=0;i<n;i++)rect(W-2,2+i*4,2,3,i==Math.floor(t/8000)%n?AMB:[55,55,62])};
const fit3=(s,w)=>fC(s,w),text3L=(s,w,x,y,c)=>t3P(fC(s,w),x,y,c),text3CW=(s,w,cx,y,c)=>text3C(fC(s,w),cx,y,c),noMkt=(a,b)=>textC(TPL(a,b),W/2,28,1,GRY),plHome=()=>{},hla=54.5,hlo=18.54,plHav=()=>19.6,plBrg=()=>199,en=()=>S.lang=='en',BLKP=[0,0,0];
const PLI=[["....#....","....#....","....#....","...###...",".#######.","#...#...#","....#....","...###...","..#...#.."],["........#",".......#.",".######..","...####..","....###..","...#.##..","###...#..","..#...#..","..#......"]];
function planeI(cx,cy,trk,s,c){const d=((Math.round(trk/45)%8)+8)%8;cx=Math.trunc(cx);cy=Math.trunc(cy);for(let y=0;y<9;y++)for(let x=0;x<9;x++)if(PLI[d%2][y][x]=='#'){let a=x-4,b=y-4;for(let k=0;k<(d>>1);k++)[a,b]=[-b,a];rect(cx+a*s-(s>1?1:0),cy+b*s-(s>1?1:0),s,s,c)}}
const cdir=b=>(S.lang=='en'?['N','NE','E','SE','S','SW','W','NW']:['PN','PN-WSCH','WSCH','PD-WSCH','PD','PD-ZACH','ZACH','PN-ZACH'])[Math.round(b/45)%8];
function plType(c){return PLT.find(a=>a.c==c)||null}
function alT(cs){return cs.length>3&&/\d/.test(cs[3])?ALT.find(a=>cs.startsWith(a.c))||null:null}
function tPlAlert(){plHero(planes.p[0],true)}
const isnan=v=>v==null||isNaN(v),nsVal=i=>NaN,nsLim=i=>i==0?+(S.co2Alarm||1500):+((S.nsC||{})[NSD[i].k]??NSD[i].lim),nsIdx=k=>k.startsWith('ns_')?NSD.findIndex(d=>d.k==k.slice(3)):-1;
"""
head += "const NSD=[" + nst("NSD[]") + "].map(a=>({k:a[0],pl:a[1],en:a[2],apl:a[3],aen:a[4],u:a[5],lo:a[6],hi:a[7],lim:a[8],up:a[9],c:a[10]})),NSI=[" + nst("NSI[][16]") + "],SYD=[" + nst("SYD[]") + "].map(a=>({k:a[0],ic:a[1],c:a[2]})),SYI=[" + nst("SYI[][16]") + "],syIdx=k=>k.startsWith('sy_')?SYD.findIndex(d=>d.k==k.slice(3)):-1;\n"
s = head + s.replace("plHome(hla, hlo);", "").replace("let hla, hlo;", "").replace("BLK", "BLKP").strip() + "\n/*/SAMOLOTY*/"
h = open(f).read(); i = h.index("/*SAMOLOTY*/"); j = h.index("/*/SAMOLOTY*/") + len("/*/SAMOLOTY*/"); open(f, "w").write(h[:i] + s + h[j:]); print("samoloty:", len(re.findall(r"^function", s, re.M)), "funkcji,", len(s), "znaków")
