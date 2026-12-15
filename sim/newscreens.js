/* ---------- język ---------- */
const PH={'ZA BLISKO':'TOO CLOSE','CM DO STOP':'CM TO STOP','IDEALNIE':'PERFECT','JEDZ':'GO','WOLNO':'SLOW','COFNIJ':'BACK','< LEWO':'< LEFT','PRAWO >':'RIGHT >','PROSTO':'STRAIGHT',
'W GARAZU':'IN GARAGE','W POKOJU':'IN ROOM','PRZEGLAD ZA':'SERVICE IN','WIFI OK':'WIFI OK','TERAZ GRA':'NOW PLAYING','DOM TERAZ':'HOME NOW','PELNA ZA':'FULL IN','WESOLYCH':'MERRY','SWIAT':'XMAS','WIGILIA':'XMAS EVE',
'SZEROKIEJ DROGI':'SAFE TRIP','UWAGA SLISKO':'SLIPPERY','PACZKA DZIS':'PARCEL TODAY','DOSTAWA':'DELIVERY'};
const WD={DZIS:'TODAY',JUTRO:'TMRW',ZA:'IN',DNI:'DAYS',DZIEN:'DAY',OPADY:'RAIN',KURSY:'RATES',WILG:'HUM','WILG.':'HUM',ZEWN:'OUT','ZEWN.':'OUT',POKOJ:'ROOM',GARAZ:'GARAGE',SIEC:'NET',DOM:'HOME',
CZUJNIKI:'SENSORS',CZUJ:'SENS',CZAS:'UP',PRACY:'TIME',WERSJA:'VERSION',LADUJE:'CHARGING',MOC:'POWER',KONIEC:'DONE',GIELDA:'STOCKS',DOBRA:'GOOD',WSCHOD:'SUNRISE',ZACHOD:'SUNSET',
PARKOWANIA:'PARKINGS',SREDNIO:'AVERAGE',OLEJ:'OIL',ZIMOWKI:'TIRES',PACZKA:'PARCEL',KURIER:'COURIER',PRZEWIETRZ:'VENTILATE',KONFIGURACJA:'SETUP',LACZENIE:'CONNECTING',POLACZONO:'CONNECTED',
ADRES:'ADDRESS',TYDZIEN:'WEEK',ROKU:'YEAR',CISN:'PRESS',WIATR:'WIND',PORYWY:'GUSTS',DESZCZ:'RAIN',OD:'FROM',SZCZYT:'PEAK',PLASTIK:'PLASTIC',PAPIER:'PAPER',DOBRZE:'GOOD',SREDNIE:'FAIR',ZLE:'BAD',
ALARM:'ALARM',WYWIETRZ:'VENTILATE',BRAMA:'DOOR',OTWARTA:'OPEN',AWARIA:'FAULT',CZUJNIK:'SENSOR',SPRAWDZ:'CHECK',PRZEWOD:'CABLE',SWIATLO:'LIGHT',WITAJ:'HELLO',KALIBRACJA:'CALIBRATION',
CEL:'TARGET',ZAPISANO:'SAVED',POMIAR:'MEASURING',POZIOM:'LEVEL',SLISKO:'SLIPPERY',DO:'TO',W:'IN',ROK:'YEAR',WILGOTNOSC:'HUMIDITY',CISNIENIE:'PRESSURE',LACZE:'LINK',MIESIAC:'MONTH',
PODLACZ:'JOIN',SIE:'',ZESKANUJ:'SCAN',KOD:'CODE',STRONA:'PAGE',START:'BOOT',ZOSTALO:'LEFT',PRZYJEMNIE:'COMFY',CHLODNO:'COOL',CIEPLO:'WARM',SUCHO:'DRY',WILGOTNO:'HUMID'};
function L(s){if(S.lang!='en')return s;if(PH[s])return PH[s];return s.split(' ').map(w=>WD[w]!==undefined?WD[w]:w).filter((w,i,a)=>w!==''||i==a.length-1).join(' ')}
const DN_PL=DN.slice(),DS_PL=DS.slice(),MN_PL=MN.slice();
const DN_EN=['SUNDAY','MONDAY','TUESDAY','WEDNESDAY','THURSDAY','FRIDAY','SATURDAY'],DS_EN=['SU','MO','TU','WE','TH','FR','SA'];
const MN_EN=['JANUARY','FEBRUARY','MARCH','APRIL','MAY','JUNE','JULY','AUGUST','SEPTEMBER','OCTOBER','NOVEMBER','DECEMBER'];
function setLang(l){S.lang=l;const e=l=='en';for(let i=0;i<7;i++){DN[i]=(e?DN_EN:DN_PL)[i];DS[i]=(e?DS_EN:DS_PL)[i]}for(let i=0;i<12;i++)MN[i]=(e?MN_EN:MN_PL)[i]}

/* ---------- pomocnicze ---------- */
const F3={'0':[7,5,5,5,7],'1':[2,6,2,2,7],'2':[6,1,2,4,7],'3':[6,1,2,1,6],'4':[5,5,7,1,1],'5':[7,4,6,1,6],'6':[3,4,7,5,7],'7':[7,1,2,2,2],'8':[7,5,7,5,7],'9':[7,5,7,1,6],
P:[6,5,6,4,4],W:[5,5,7,7,5],S:[3,4,2,1,6],C:[3,4,4,4,3],N:[5,7,7,7,5],T:[7,2,2,2,2],M:[5,7,7,5,5],F:[7,4,6,4,4],H:[5,5,7,5,5],A:[2,5,7,5,5],':':[0,2,0,2,0],'.':[0,0,0,0,2],'-':[0,0,7,0,0],'%':[5,1,2,4,5],' ':[0,0,0,0,0],
D:[6,5,5,5,6],E:[7,4,6,4,7],I:[7,2,2,2,7],K:[5,5,6,5,5],L:[4,4,4,4,7],O:[2,5,5,5,2],R:[6,5,6,5,5],U:[5,5,5,5,7],X:[5,5,2,5,5],Y:[5,5,2,2,2],Z:[7,1,2,4,7],B:[6,5,6,5,6],G:[3,4,5,5,3],J:[1,1,1,5,2],V:[5,5,5,5,2],Q:[2,5,5,6,3],'/':[1,1,2,4,4],'°':[2,5,2,0,0]};
const tw3=s=>s.length*4-1;
function text3(s,x,y,c){[...s].forEach((ch,n)=>{(F3[ch]||F3[' ']).forEach((r,j)=>{for(let i=0;i<3;i++)if(r&(4>>i))px(x+n*4+i,y+j,c)})})}
const text3C=(s,cx,y,c)=>text3(s,Math.round(cx-tw3(s)/2),y,c);
function line(x0,y0,x1,y1,c,th){const n=Math.max(Math.abs(x1-x0),Math.abs(y1-y0),1)*2;for(let i=0;i<=n;i++){const x=x0+(x1-x0)*i/n,y=y0+(y1-y0)*i/n;if(th>1)rect(Math.round(x-th/2),Math.round(y-th/2),th,th,c);else px(x,y,c)}}
function ring(cx,cy,r,c){for(let a=0;a<360;a+=2){const q=a*Math.PI/180;px(cx+Math.cos(q)*r,cy+Math.sin(q)*r,c)}}
const WARM=[255,236,215];
const clkCol=()=>S.xmas?WARM:[150,210,255];

/* ---------- zegar: warianty ---------- */
function cBig(){
  const d=new Date(),s=d.getSeconds(),str=pad(d.getHours())+(s%2?':':' ')+pad(d.getMinutes());
  let k=1;for(let q=8;q>=1;q--)if(tw(str,q)<=W-4&&7*q<=46){k=q;break}
  const y=Math.round((H-7*k-11)/2);textC(str,W/2,y,k,clkCol());
  textC(DS[d.getDay()]+' '+pad(d.getDate())+'.'+pad(d.getMonth()+1),W/2,y+7*k+5,1,GRY);
}
function cSec(){
  const d=new Date(),hm=pad(d.getHours())+':'+pad(d.getMinutes()),ss=':'+pad(d.getSeconds());
  let k=1;for(let q=5;q>=1;q--)if(tw(hm+ss,q)<=W-4){k=q;break}
  const x=Math.round((W-tw(hm+ss,k))/2),y=Math.round((H-7*k)/2)-(one()?6:4);
  text(hm,x,y,k,clkCol());text(ss,x+hm.length*6*k,y,k,AMB);
  const yb=y+7*k+5;textC(DN[d.getDay()],W/2,yb,1,GRY);
}
function cAna(){
  const d=new Date(),cx=32,cy=32,r=29,h=d.getHours()%12,m=d.getMinutes(),s=d.getSeconds()+d.getMilliseconds()/1000;
  ring(cx,cy,r,[70,70,80]);
  for(let i=0;i<12;i++){const q=i*Math.PI/6;const r1=i%3?r-3:r-6;line(cx+Math.cos(q)*r1,cy+Math.sin(q)*r1,cx+Math.cos(q)*(r-1),cy+Math.sin(q)*(r-1),i%3?GRY:WHT,i%3?1:2)}
  const hand=(a,len,c,th)=>line(cx,cy,cx+Math.sin(a)*len,cy-Math.cos(a)*len,c,th);
  hand((h+m/60)*Math.PI/6,r*0.5,WHT,2);hand((m+s/60)*Math.PI/30,r*0.78,clkCol(),2);hand(s*Math.PI/30,r*0.88,RED,1);disc(cx,cy,2,AMB);
  if(!one()){const c=RF(),w=rwF();const str=pad(d.getHours())+':'+pad(m);const k=fitK(str,3,w);textC(str,c,6,k,clkCol());
    textC(DN[d.getDay()],c,6+7*k+6,fitK(DN[d.getDay()],2,w)>1&&S.n==3?2:1,GRY);textC(d.getDate()+' '+MN[d.getMonth()],c,52,1,[100,100,108])}
}
function cAmPm(){
  const d=new Date(),h=d.getHours(),h12=(h%12)||12,str=h12+((d.getSeconds()%2)?':':' ')+pad(d.getMinutes()),ap=h<12?'AM':'PM';
  let k=1;for(let q=7;q>=1;q--)if(tw(str,q)+tw(ap,Math.max(1,q>>1))+4<=W-4&&7*q<=46){k=q;break}
  const k2=Math.max(1,k>>1),tot=tw(str,k)+4+tw(ap,k2),x=Math.round((W-tot)/2),y=Math.round((H-7*k-11)/2);
  text(str,x,y,k,clkCol());text(ap,x+tw(str,k)+4,y,k2,AMB);textC(DS[d.getDay()]+' '+pad(d.getDate())+'.'+pad(d.getMonth()+1),W/2,y+7*k+5,1,GRY);
}
const SEG={0:'abcdef',1:'bc',2:'abged',3:'abgcd',4:'fgbc',5:'afgcd',6:'afgedc',7:'abc',8:'abcdefg',9:'abcdfg'};
function seg7(x,y,w,h,t,dg,c,off){const m=(h-3*t)/2,on=SEG[dg],Sx={a:[x+t,y,w-2*t,t],b:[x+w-t,y+t,t,m],c:[x+w-t,y+2*t+m,t,m],d:[x+t,y+h-t,w-2*t,t],e:[x,y+2*t+m,t,m],f:[x,y+t,t,m],g:[x+t,y+t+m,w-2*t,t]};
  for(const k in Sx){const r=Sx[k].map(Math.round);rect(r[0],r[1],r[2],r[3],on.includes(k)?c:off)}}
function cSeg(){
  const d=new Date(),dg=pad(d.getHours())+pad(d.getMinutes()),gap=one()?2:4,col=6;
  const dh=one()?30:S.n==2?44:50,dw=Math.min(Math.round(dh*0.56),Math.floor((W-8-col-3*gap)/4)),t=Math.max(2,Math.round(dh/10));
  const tot=4*dw+3*gap+col,x0=Math.round((W-tot)/2),y0=Math.round((H-dh)/2)-(one()?6:0);
  const c=[255,40,30],off=[45,8,8];let x=x0;
  for(let i=0;i<4;i++){seg7(x,y0,dw,dh,t,dg[i],c,off);x+=dw+gap;if(i==1){if(d.getSeconds()%2){rect(x+1,y0+Math.round(dh*0.3),t,t,c);rect(x+1,y0+Math.round(dh*0.65),t,t,c)}x+=col}}
  if(one())textC(DS[d.getDay()]+' '+pad(d.getDate())+'.'+pad(d.getMonth()+1),32,y0+dh+5,1,GRY);
}
function cBin(){
  const d=new Date(),v=[d.getHours(),d.getMinutes(),d.getSeconds()],cols=[];v.forEach(n=>{cols.push(Math.floor(n/10),n%10)});
  const s=one()?7:S.n==2?9:10,g=one()?2:4,gg=one()?3:8,bw=6*s+5*g+2*gg,x0=Math.round((W-bw)/2),y0=one()?6:4;
  const COL=[CY,CY,GRN,GRN,AMB,AMB];let x=x0;
  cols.forEach((n,i)=>{for(let b=0;b<4;b++){const on=(n>>(3-b))&1;rect(x,y0+b*(s+g),s,s,on?COL[i]:[30,30,34])}x+=s+g+(i%2?gg:0)});
  const yl=y0+4*(s+g)+2;['H','M','S'].forEach((l,i)=>text3C(l,x0+i*(2*s+g+gg)+s+Math.round(g/2),yl,GRY));
  if(!one())textC(pad(v[0])+':'+pad(v[1])+':'+pad(v[2]),W/2,yl+8,1,[100,100,108]);
}
/* ---------- data: warianty ---------- */
function dCard(){
  const d=new Date(),cw=one()?52:56,x=one()?6:4,y=one()?3:4;
  rect(x,y,cw,14,[200,30,30]);text3C(MN[d.getMonth()].slice(0,3)+' '+d.getFullYear(),x+cw/2,y+5,WHT);
  rect(x,y+14,cw,one()?44:52,[28,28,32]);textC(String(d.getDate()),x+cw/2,y+19,one()?3:4,WHT);
  text3C(DN[d.getDay()].slice(0,3),x+cw/2,y+(one()?50:52),(d.getDay()%6==0)?[255,90,90]:GRY);
  if(!one()){const c=RF(),w=rwF(),doy=Math.floor((d-new Date(d.getFullYear(),0,1))/864e5)+1;
    textC(DN[d.getDay()],c,6,fitK(DN[d.getDay()],2,w),(d.getDay()%6==0)?[255,90,90]:WHT);
    textC(L('TYDZIEN')+' '+isoWeek(d),c,30,1,AMB);textC(L('DZIEN')+' '+doy+'/'+(isLeap(d.getFullYear())?366:365),c,42,1,GRY)}
}
function isLeap(y){return(y%4==0&&y%100!=0)||y%400==0}
function isoWeek(d){const t=new Date(Date.UTC(d.getFullYear(),d.getMonth(),d.getDate()));const n=t.getUTCDay()||7;t.setUTCDate(t.getUTCDate()+4-n);const y0=new Date(Date.UTC(t.getUTCFullYear(),0,1));return Math.ceil(((t-y0)/864e5+1)/7)}
function dMonth(){
  const d=new Date(),y=d.getFullYear(),m=d.getMonth(),first=(new Date(y,m,1).getDay()+6)%7,dim=new Date(y,m+1,0).getDate(),cw=9,x0=1,y0=1;
  const hd=S.lang=='en'?'MTWTFSS':'PWSCPSN';[...hd].forEach((c,i)=>text3C(c,x0+i*cw+4,y0,i>=5?[255,90,90]:GRY));
  for(let n=1;n<=dim;n++){const i=first+n-1,cx=x0+(i%7)*cw+4,cy=y0+8+Math.floor(i/7)*9,wk=i%7>=5;
    if(n==d.getDate()){rect(cx-5,cy-2,cw+1,9,AMB);text3C(String(n),cx,cy,K)}else text3C(String(n),cx,cy,wk?[220,80,80]:[190,190,196])}
  if(!one()){const c=RF(),w=rwF();textC(MN_PL===MN?MN[m]:MN[m],c,8,fitK(MN[m],2,w),WHT);textC(String(y),c,34,2,AMB);textC(L('TYDZIEN')+' '+isoWeek(d),c,53,1,GRY)}
}
function dYear(){
  const d=new Date(),y=d.getFullYear(),doy=Math.floor((d-new Date(y,0,1))/864e5)+1,tot=isLeap(y)?366:365,pct=Math.floor(doy/tot*100);
  const s1=L('TYDZIEN')+' '+isoWeek(d);textC(s1,W/2,4,fitK(s1,2,W-4),WHT);
  textC(L('DZIEN')+' '+doy+'/'+tot,W/2,24,1,GRY);rect(4,38,W-8,8,DIM);rect(4,38,Math.round((W-8)*doy/tot),8,AMB);
  for(let mm=1;mm<12;mm++){const x=4+Math.round((W-8)*(new Date(y,mm,1)-new Date(y,0,1))/864e5/tot);px(x,47,GRY)}
  textC(y+' · '+pct+'%',W/2,52,1,AMB);
}
/* ---------- pogoda: warianty ---------- */
const HRS=[-2,-2,-3,-3,-3,-2,-1,0,1,1,0,-1,-1],RAIN=[10,10,20,40,70,80,60,40,20,10,10,5];
function wBig(){
  const s=WX.t+'°';let k=1;for(let q=7;q>=1;q--)if(tw(s,q)<=W-(one()?4:52)&&7*q<=48){k=q;break}
  if(one()){textC(s,32,8,k,tcol(WX.t));textC(WX.city,32,54,1,GRY);return}
  wxIcon('snow',24,24,2);textC(s,RF(),Math.round((H-7*k)/2)-4,k,tcol(WX.t));textC(WX.city,RF(),56,1,GRY);
}
function wHour(){
  text(L('TERAZ')+' '+WX.t+'°',2,2,1,tcol(WX.t));const s2='12H';text3(s2,W-tw3(s2)-2,3,GRY);
  const x0=4,x1=W-4,y0=16,y1=52,mn=Math.min(...HRS)-1,mx=Math.max(...HRS)+1,n=HRS.length;
  const X=i=>x0+(x1-x0)*i/(n-1),Y=v=>y1-(y1-y0)*(v-mn)/(mx-mn);
  for(let v=Math.ceil(mn);v<=mx;v++)if(v==0)for(let x=x0;x<x1;x+=2)px(x,Y(0),[60,60,70]);
  for(let i=0;i<n-1;i++)line(X(i),Y(HRS[i]),X(i+1),Y(HRS[i+1]),tcol(HRS[i]),2);
  const hr=new Date().getHours();for(let i=0;i<n;i+=3){text3C(String((hr+i)%24),X(i),57,GRY);px(X(i),y1+2,GRY)}
}
function wRain(){
  const mxp=Math.max(...RAIN);text(L('OPADY'),2,2,1,CY);const s=mxp+'%';text(s,W-tw(s,1)-2,2,1,WHT);
  const n=RAIN.length,bw=Math.floor((W-8)/n);
  RAIN.forEach((p,i)=>{const h=Math.round(p/100*36);rect(4+i*bw,52-h,bw-1,h,mix([40,80,160],[90,180,255],p/100))});
  const hr=new Date().getHours();for(let i=0;i<n;i+=3)text3C(String((hr+i)%24),4+i*bw+bw/2,56,GRY);
}
function wWind(){
  const deg=250,spd=18,gu=35,cx=one()?32:24,cy=one()?22:32,r=one()?18:20;
  ring(cx,cy,r,[60,60,70]);text3C('N',cx,cy-r-1>0?cy-r-2:0,GRY);
  const a=deg*Math.PI/180,dx=Math.sin(a),dy=-Math.cos(a);line(cx+dx*r*0.8,cy+dy*r*0.8,cx-dx*r*0.8,cy-dy*r*0.8,CY,2);
  const tx=cx-dx*r*0.8,ty=cy-dy*r*0.8;line(tx,ty,tx+dx*6+dy*4,ty+dy*6-dx*4,CY,2);line(tx,ty,tx+dx*6-dy*4,ty+dy*6+dx*4,CY,2);
  if(one()){textC(spd+' KM/H',32,46,1,WHT);textC(L('PORYWY')+' '+gu,32,56,1,GRY);return}
  const c=R2();textC(L('WIATR'),c,4,1,GRY);textC(String(spd),c,14,3,WHT);textC('KM/H',c,38,1,WHT);textC(L('PORYWY')+' '+gu,c,50,1,AMB);
  if(S.n==3){textC('WSW',160,10,3,CY);textC(deg+'°',160,40,1,GRY)}
}
function drop(cx,cy,r,c){for(let j=0;j<r*2;j++){const w=Math.round(Math.sqrt(Math.max(0,j))*r/Math.sqrt(2*r)*1.1);rect(cx-w,cy-2*r+j,2*w+1,1,c)}disc(cx,cy,r,c)}
function wHum(){
  const hu=86,pr=1013;
  if(one()){drop(14,20,7,CY);text(hu+'%',26,10,2,WHT);textC(L('CISN')+' '+pr,32,40,1,GRY);textC('HPA',32,51,1,GRY);return}
  drop(24,30,10,CY);const c=R2();textC(L('WILG'),c,4,1,GRY);textC(hu+'%',c,14,3,WHT);textC(L('CISN')+' '+pr,c,44,1,AMB);textC('HPA',c,54,1,GRY);
  if(S.n==3){textC(L('PUNKT'),160,4,1,GRY);textC('-4°',160,16,3,BLU);textC(L('ROSY')==='ROSY'?'ROSY':L('ROSY'),160,44,1,GRY)}
}
/* ---------- dom ---------- */
function sCo2(){
  const v=1180,lvl=v<800?0:v<1200?1:2,c=[GRN,AMB,RED][lvl],word=['DOBRZE','SREDNIE','PRZEWIETRZ'][lvl];
  if(one()){textC('CO2',32,2,1,GRY);textC(String(v),32,12,2,c);textC('PPM',32,30,1,GRY);textC(L(word),32,42,1,lvl==2&&blink()?K:c)}
  else{textC('CO',24,8,3,WHT);text('2',41,22,1,WHT);textC('PPM',24,38,1,GRY);const cc=RF(),w=rwF();textC(String(v),cc,4,fitK(String(v),4,w),c);textC(L(word),cc,38,fitK(L(word),2,w),c)}
  const bx=4,bw=W-8;[[0,800,GRN],[800,1200,AMB],[1200,2000,RED]].forEach(([a,b,col])=>rect(bx+Math.round(bw*a/2000),58,Math.round(bw*(b-a)/2000)-1,4,mix(col,K,.4)));
  arrow(bx+Math.round(bw*Math.min(v,1990)/2000),53,0,4,WHT);
}
/* ---------- system / połączenie ---------- */
const DEV={ssid:'PIXELDESK-3F2A',ap:'192.168.4.1',ip:'192.168.1.47',net:'DOM_5G',ver:'26.001312'};
function qrDraw(txt,x,y,sc,fg,bg){
  if(typeof qrcode!=='function'){rect(x,y,25*sc,25*sc,[40,40,40]);return 25*sc}
  const q=qrcode(0,'L');q.addData(txt);q.make();const n=q.getModuleCount(),s=sc;rect(x-2,y-2,n*s+4,n*s+4,bg);
  for(let r=0;r<n;r++)for(let c=0;c<n;c++)if(q.isDark(r,c))rect(x+c*s,y+r*s,s,s,fg);return n*s;
}
function sysBoot(){
  const ph=(t%3000)/3000,s='PIXELDESK',k=fitK(s,one()?1:3,W-6),x=Math.round((W-tw(s,k))/2),y=one()?18:12;
  [...s].forEach((ch,i)=>{const hue=(i/9+t/2000)%1;text(ch,x+i*6*k,y,k,hsl(hue))});
  textC(one()?'BY MOWMIMEJT':'BY MOWMIMEJT',W/2,y+7*k+6,1,GRY);
  rect(8,56,W-16,3,DIM);rect(8,56,Math.round((W-16)*ph),3,AMB);text3(DEV.ver,W-tw3(DEV.ver)-2,1,[90,90,96]);
}
function hsl(h){const f=n=>{const k=(n+h*12)%12;return 0.5-0.5*Math.max(-1,Math.min(k-3,9-k,1))};return[f(0)*255|0,f(8)*255|0,f(4)*255|0].map(v=>Math.max(40,v))}
function sysAP(){
  const url='WIFI:T:nopass;S:'+DEV.ssid+';;';
  if(one()){if(Math.floor(t/4000)%2){qrDraw(url,7,7,2,K,WHT)}else{textC(L('KONFIGURACJA'),32,4,1,AMB);text3C(L('PODLACZ SIE')+':',32,16,GRY);text3C(DEV.ssid,32,24,WHT);text3C(L('ADRES')+':',32,36,GRY);text3C(DEV.ap,32,44,CY);text3C('QR >>',32,56,[90,90,96])}return}
  qrDraw(url,7,7,2,K,WHT);const c=RF(),w=rwF();
  textC(L('KONFIGURACJA'),c,3,fitK(L('KONFIGURACJA'),2,w),AMB);text3C(L('ZESKANUJ KOD')+' / WIFI:',c,22,GRY);
  const k=tw(DEV.ssid,1)<=w?1:0;if(k)textC(DEV.ssid,c,30,1,WHT);else text3C(DEV.ssid,c,31,WHT);
  text3C(L('STRONA')+':',c,44,GRY);textC(DEV.ap,c,52,1,CY);
}
function sysConn(){
  const ph=Math.floor(t/350)%5,cx=one()?32:24,cy=one()?30:40;
  [0.25,0.5,0.75,1].forEach((f,i)=>{const r=(one()?20:22)*f;for(let a=-135;a<=-45;a+=3){const q=a*Math.PI/180;px(cx+Math.cos(q)*r,cy+Math.sin(q)*r,i<ph?CY:[40,50,60])}});disc(cx,cy,1,CY);
  const dots='.'.repeat(Math.floor(t/400)%4);
  if(one()){textC(L('LACZENIE'),32,38,1,WHT);textC(DEV.net,32,50,1,GRY);text(dots,52,38,1,WHT);return}
  const c=RF();textC(L('LACZENIE')+dots.padEnd(3,' '),c,10,fitK(L('LACZENIE')+'...',2,rwF()),WHT);textC(L('SIEC'),c,34,1,GRY);textC(DEV.net,c,46,1,CY);
}
function sysOk(){
  const cx=one()?32:24,cy=one()?18:28;disc(cx,cy,one()?12:16,GRN);const r=one()?12:16;line(cx-r*0.45,cy,cx-r*0.1,cy+r*0.4,K,2);line(cx-r*0.1,cy+r*0.4,cx+r*0.5,cy-r*0.35,K,2);
  if(one()){textC(L('POLACZONO'),32,36,1,GRN);textC(DEV.ip,32,48,1,WHT);return}
  const c=S.n==3?R2():RF();textC(L('POLACZONO'),c,6,fitK(L('POLACZONO'),2,S.n==3?rw2:rwF()),GRN);textC(DEV.net,c,26,1,GRY);textC(DEV.ip,c,40,1,WHT);text3C('HTTP://'+DEV.ip,c,54,CY);
  if(S.n==3)qrDraw('http://'+DEV.ip,135,7,2,K,WHT);
}
