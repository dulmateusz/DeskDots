/* ===== wersja 2: 10 wariantów w każdej grupie ===== */
const today0=()=>{const d=new Date();return new Date(d.getFullYear(),d.getMonth(),d.getDate())};
const dayDiff=(a,b)=>Math.round((b-a)/864e5);
function tzTime(tz){try{const p=new Intl.DateTimeFormat('en-GB',{timeZone:tz,hour:'2-digit',minute:'2-digit',weekday:'short',hour12:false}).formatToParts(new Date());const g=k=>(p.find(x=>x.type==k)||{}).value;return{h:g('hour'),m:g('minute'),wd:g('weekday')}}catch(e){return{h:'--',m:'--',wd:''}}}
/* zegar */
function cWorld(){
  const Z=S.zones.slice(0,one()?2:Math.max(2,S.n)),loc=new Date().toLocaleDateString('en-GB',{weekday:'short'});
  if(one()){Z.forEach(([lab,tz],i)=>{const q=tzTime(tz);text3(lab,2,4+i*30,GRY);textC(q.h+':'+q.m,36,i*30+2,2,i?AMB:clkCol());if(q.wd!=loc)text3(q.wd.toUpperCase(),2,12+i*30,[90,90,96])});return}
  const cw=W/Z.length;Z.forEach(([lab,tz],i)=>{const q=tzTime(tz),cx=cw*i+cw/2;textC(lab,cx,6,1,i?GRY:WHT);textC(q.h+':'+q.m,cx,22,cw>=90?3:2,i?AMB:clkCol());
    if(q.wd!=loc)text3C((q.wd||'').toUpperCase(),cx,50,[110,110,118]);if(i)for(let y=4;y<60;y+=3)px(Math.round(cw*i),y,DIM)});
}
function cDots(){
  const d=new Date(),h=d.getHours(),m=d.getMinutes(),s=d.getSeconds();
  if(one()){for(let i=0;i<24;i++)disc(4+(i%12)*5,5+Math.floor(i/12)*6,1,i<h?AMB:i==h?WHT:[45,45,50]);
    for(let i=0;i<60;i++)rect(3+(i%10)*6,20+Math.floor(i/10)*6,4,4,i<m?CY:i==m&&s%2?WHT:[40,40,46]);return}
  const gw=W-8,hs=gw/24;for(let i=0;i<24;i++)disc(Math.round(4+hs*i+hs/2),8,Math.min(3,Math.floor(hs/2)-1),i<h?AMB:i==h?WHT:[45,45,50]);
  const ms=gw/30;for(let i=0;i<60;i++){const x=Math.round(4+ms*(i%30)),y=22+Math.floor(i/30)*10;rect(x,y,Math.max(2,Math.floor(ms)-2),7,i<m?CY:i==m&&s%2?WHT:[40,40,46])}
  textC(pad(h)+':'+pad(m),W/2,48,S.n==3?2:1,clkCol());
}
/* data */
function dBig(){const d=new Date(),s=pad(d.getDate())+'.'+pad(d.getMonth()+1);let k=1;for(let q=8;q>=1;q--)if(tw(s,q)<=W-4&&7*q<=44){k=q;break}
  const y=Math.round((H-7*k-11)/2);textC(s,W/2,y,k,WHT);textC(DN[d.getDay()]+' '+d.getFullYear(),W/2,y+7*k+5,1,d.getDay()%6==0?[255,90,90]:GRY)}
function easter(y){const a=y%19,b=Math.floor(y/100),c=y%100,d=Math.floor(b/4),e=b%4,f=Math.floor((b+8)/25),g=Math.floor((b-f+1)/3),h=(19*a+b-d-g+15)%30,i=Math.floor(c/4),k=c%4,l=(32+2*e+2*i-h-k)%7,m=Math.floor((a+11*h+22*l)/451),mo=Math.floor((h+l-7*m+114)/31),da=((h+l-7*m+114)%31)+1;return new Date(y,mo-1,da)}
function holidays(y){const E=easter(y),ad=(n)=>new Date(E.getFullYear(),E.getMonth(),E.getDate()+n);
  return[[new Date(y,0,1),'NOWY ROK','NEW YEAR'],[new Date(y,0,6),'TRZECH KRÓLI','EPIPHANY'],[E,'WIELKANOC','EASTER'],[ad(1),'PONIEDZ. WIELK.','EASTER MON'],[new Date(y,4,1),'ŚWIĘTO PRACY','LABOUR DAY'],[new Date(y,4,3),'3 MAJA','CONSTITUTION'],
  [ad(49),'ZIELONE ŚWIĄTKI','PENTECOST'],[ad(60),'BOŻE CIAŁO','CORPUS CHRISTI'],[new Date(y,7,15),'WNIEBOWZIĘCIE','ASSUMPTION'],[new Date(y,10,1),'WSZYSTKICH ŚW.','ALL SAINTS'],[new Date(y,10,11),'NIEPODLEGŁOŚĆ','INDEPENDENCE'],
  [new Date(y,11,24),'WIGILIA','XMAS EVE'],[new Date(y,11,25),'BOŻE NARODZENIE','CHRISTMAS'],[new Date(y,11,26),'DRUGI DZIEŃ ŚWIĄT','BOXING DAY']]}
function nextHoliday(){const t0=today0();const all=[...holidays(t0.getFullYear()),...holidays(t0.getFullYear()+1)];return all.find(h=>h[0]>=t0)}
function dHol(){const h=nextHoliday(),days=dayDiff(today0(),h[0]),nm=S.lang=='en'?h[2]:h[1],ds=pad(h[0].getDate())+'.'+pad(h[0].getMonth()+1);
  const head=days==0?L('DZIŚ'):L('ZA')+' '+days+' '+(days==1?L('DZIEŃ'):L('DNI'));
  if(one()){text3C(S.lang=='en'?'HOLIDAY':'ŚWIĘTO',32,3,GRY);const k=tw(nm,1)<=62?1:0;if(k)textC(nm,32,14,1,AMB);else text3C(nm,32,16,AMB);textC(String(days),32,28,2,WHT);text3C(ds,32,52,GRY);return}
  flag(4,14);const c=RF(),w=rwF();textC(S.lang=='en'?'NEXT HOLIDAY':'NAJBLIŻSZE ŚWIĘTO',c,3,1,GRY);textC(nm,c,18,fitK(nm,2,w),AMB);textC(head,c,40,1,WHT);textC(ds,c,52,1,GRY)}
function flag(x,y){rect(x,y,40,13,WHT);rect(x,y+13,40,13,[220,20,60]);rect(x-2,y-2,2,40,GRY)}
function moon(){const syn=29.530588853,ref=Date.UTC(2000,0,6,18,14),age=(((Date.now()-ref)/864e5)%syn+syn)%syn;return{age,frac:(1-Math.cos(2*Math.PI*age/syn))/2,phase:age/syn}}
function drawMoon(cx,cy,r){const mm=moon(),p=mm.phase;for(let y=-r;y<=r;y++){const w=Math.sqrt(r*r-y*y);for(let x=-Math.floor(w);x<=Math.floor(w);x++){const tx=w*Math.cos(2*Math.PI*p);let lit=p<0.5?(x>=tx):(x<=-tx);
  px(cx+x,cy+y,lit?[235,232,210]:[40,40,48])}}}
function dMoon(){const mm=moon(),pct=Math.round(mm.frac*100),a=mm.age,nm=a<1.8?['NÓW','NEW MOON']:a<7.4?['PRZYBYWA','WAXING']:a<9.2?['PIERWSZA KWADRA','FIRST QTR']:a<14.8?['PRZYBYWA','WAXING']:a<16.6?['PEŁNIA','FULL MOON']:a<22.1?['UBYWA','WANING']:a<23.9?['OSTATNIA KWADRA','LAST QTR']:['UBYWA','WANING'];
  const toFull=Math.round(((14.77-a)%29.53+29.53)%29.53),s=S.lang=='en'?nm[1]:nm[0];
  if(one()){drawMoon(32,22,16);textC(pct+'%',32,42,1,WHT);text3C(s,32,54,GRY);return}
  drawMoon(24,32,22);const c=RF(),w=rwF();textC(s,c,6,fitK(s,2,w),WHT);textC(pct+'%',c,28,2,AMB);textC((S.lang=='en'?'FULL IN ':'PEŁNIA ZA ')+toFull+(S.lang=='en'?' D':' DNI'),c,50,1,GRY)}
function dSeason(){const d=today0(),y=d.getFullYear(),S4=[[new Date(y,2,20),'WIOSNA','SPRING',[120,220,90]],[new Date(y,5,21),'LATO','SUMMER',[255,200,40]],[new Date(y,8,23),'JESIEŃ','AUTUMN',[230,120,40]],[new Date(y,11,21),'ZIMA','WINTER',[150,200,255]]];
  let cur=S4[3],nxt=S4[0],start=new Date(y-1,11,21);for(let i=0;i<4;i++){if(d>=S4[i][0]){cur=S4[i];start=S4[i][0];nxt=i<3?S4[i+1]:[new Date(y+1,2,20),'WIOSNA','SPRING',[120,220,90]]}}
  if(d<S4[0][0]){nxt=S4[0]}
  const left=dayDiff(d,nxt[0]),tot=dayDiff(start,nxt[0])||90,nm=S.lang=='en'?cur[2]:cur[1],nn=S.lang=='en'?nxt[2]:nxt[1];
  if(one()){textC(nm,32,4,1,cur[3]);textC(String(left),32,16,3,WHT);text3C((S.lang=='en'?'TO ':'DO: ')+nn,32,42,GRY);rect(4,54,56,4,DIM);rect(4,54,Math.round(56*(1-left/tot)),4,cur[3]);return}
  if(cur[1]=='ZIMA'){for(let i=0;i<6;i++){const a=i*Math.PI/3;line(24,30,24+Math.cos(a)*16,30+Math.sin(a)*16,cur[3],2)}}else sunI(24,30,10);
  const c=RF(),w=rwF();textC(nm,c,4,fitK(nm,2,w),cur[3]);textC((S.lang=='en'?nn+' IN ':'DO: '+nn+' – ')+left+(S.lang=='en'?' D':' DNI'),c,28,1,WHT);rect(SPL+4,44,W-SPL-10,6,DIM);rect(SPL+4,44,Math.round((W-SPL-10)*(1-left/tot)),6,cur[3])}
function dWeekend(){const d=new Date(),wd=d.getDay(),we=wd==0||wd==6;
  if(we){textC(L('WEEKEND!'),W/2,14,one()?1:3,GRN);text3C(S.lang=='en'?'ENJOY':'ODPOCZYWAJ',W/2,46,GRY);return}
  const fri=new Date(d.getFullYear(),d.getMonth(),d.getDate()+(5-wd),S.workEnd,0),ms=fri-d,dd=Math.floor(ms/864e5),hh=Math.floor(ms%864e5/36e5);
  const s=(dd?dd+(S.lang=='en'?'D ':' DNI '):'')+hh+'H';textC(S.lang=='en'?'TO WEEKEND':'DO WEEKENDU',W/2,4,1,GRY);textC(s,W/2,16,fitK(s,3,W-4),AMB);
  const bw=(W-8)/5;for(let i=0;i<5;i++)rect(Math.round(4+i*bw),48,Math.round(bw)-2,6,i<wd-1?GRN:i==wd-1?AMB:DIM);for(let i=0;i<5;i++)text3C(DS[(i+1)%7],Math.round(4+i*bw+bw/2),56,GRY)}
function dMonthProg(){const d=new Date(),y=d.getFullYear(),m=d.getMonth(),dim=new Date(y,m+1,0).getDate(),q=Math.floor(m/3)+1,nm=MN_PL===MN?MN[m]:MN[m];
  textC(S.lang=='en'?MN_EN[m]:['STYCZEŃ','LUTY','MARZEC','KWIECIEŃ','MAJ','CZERWIEC','LIPIEC','SIERPIEŃ','WRZESIEŃ','PAŹDZIERNIK','LISTOPAD','GRUDZIEŃ'][m],W/2,4,one()?1:2,WHT);
  rect(4,26,W-8,8,DIM);rect(4,26,Math.round((W-8)*d.getDate()/dim),8,AMB);textC(d.getDate()+'/'+dim+'  '+(S.lang=='en'?'LEFT ':'ZOSTAŁO ')+(dim-d.getDate()),W/2,40,1,GRY);text3C('Q'+q+' '+y,W/2,54,[110,110,118])}
/* pogoda */
function wFeel(){const fl=-7,uv=0,s=deg(fl);
  if(one()){textC(S.lang=='en'?'FEELS':'ODCZUW.',32,3,1,GRY);textC(s,32,14,3,tcol(fl));textC('UV '+uv,32,44,1,GRN);return}
  thermo(18,8,34,8,BLU);const c=R2();textC(S.lang=='en'?'FEELS LIKE':'ODCZUWALNA',c,3,1,GRY);textC(s,c,14,3,tcol(fl));textC(L('TERAZ')+' '+deg(WX.t),c,42,1,WHT);textC(S.lang=='en'?'WIND CHILL':'WIATR CHŁODZI',c,54,1,[110,110,118]);
  if(S.n==3){textC('UV',160,6,1,GRY);textC(String(uv),160,18,3,GRN);textC(S.lang=='en'?'LOW':'NISKI',160,48,1,GRN)}}
const deg=v=>v+'°';
/* dom */
function hHum(){const v=58,ok=v>=40&&v<=60,c=ok?GRN:AMB,w=ok?(S.lang=='en'?'COMFY':'KOMFORT'):v<40?(S.lang=='en'?'DRY':'SUCHO'):(S.lang=='en'?'HUMID':'WILGOTNO');
  if(one()){drop(14,22,8,CY);text(v+'%',28,12,2,WHT);textC(w,32,40,1,c);return}drop(24,32,11,CY);const cc=RF();textC(S.lang=='en'?'ROOM HUMIDITY':'WILGOTNOŚĆ POKOJU',cc,4,1,GRY);textC(v+'%',cc,16,3,WHT);textC(w,cc,46,1,c)}
function hLight(){const lux=320,b=Math.min(100,Math.round(lux/6));
  if(one()){sunI(32,16,6);textC(lux+' LX',32,32,1,WHT);rect(6,48,52,5,DIM);rect(6,48,Math.round(52*b/100),5,YEL);return}
  sunI(24,30,10);const c=RF();textC(S.lang=='en'?'LIGHT':'ŚWIATŁO',c,4,1,GRY);textC(lux+' LX',c,16,2,WHT);textC((S.lang=='en'?'AUTO BRIGHTNESS ':'AUTO JASNOŚĆ ')+b+'%',c,38,1,AMB);rect(SPL+4,50,W-SPL-10,5,DIM);rect(SPL+4,50,Math.round((W-SPL-10)*b/100),5,YEL)}
function hDesk(){const mins=312,h=Math.floor(mins/60),m=mins%60,brk=Math.floor(t/1000)%20<6;
  if(one()){text3C(S.lang=='en'?'AT DESK':'PRZY BIURKU',32,3,GRY);textC(h+'H'+pad(m),32,13,2,WHT);rect(4,34,56,5,DIM);rect(4,34,Math.round(56*mins/480),5,AMB);if(brk)textC(S.lang=='en'?'BREAK!':'PRZERWA!',32,46,1,GRN);return}
  rect(8,30,34,18,[70,70,78]);rect(11,33,28,12,CY);rect(22,48,6,4,GRY);rect(14,52,22,2,GRY);
  const c=RF();textC(S.lang=='en'?'AT DESK TODAY':'PRZY BIURKU DZIŚ',c,3,1,GRY);textC(h+'H '+pad(m)+'M',c,14,2,WHT);rect(SPL+4,34,W-SPL-10,6,DIM);rect(SPL+4,34,Math.round((W-SPL-10)*mins/480),6,AMB);
  textC(brk?(S.lang=='en'?'TIME FOR A BREAK':'CZAS NA PRZERWĘ'):(S.lang=='en'?'LAST BREAK 48 MIN AGO':'PRZERWA 48 MIN TEMU'),c,48,1,brk?GRN:[110,110,118])}
function hPomo(){const T=25*60,el=Math.floor(t/1000)%T,left=T-el,mm=pad(Math.floor(left/60)),ss=pad(left%60),f=el/T;
  const cx=one()?32:24,cy=one()?24:32,r=one()?20:22;for(let a=0;a<360;a+=3){const q=(a-90)*Math.PI/180;const on=a/360<f;px(cx+Math.cos(q)*r,cy+Math.sin(q)*r,on?RED:[60,30,30]);px(cx+Math.cos(q)*(r-1),cy+Math.sin(q)*(r-1),on?RED:[60,30,30])}
  if(one()){textC(mm+':'+ss,32,21,1,WHT);text3C('POMODORO',32,54,GRY);return}textC(mm,cx,29,1,WHT);const c=RF();textC('POMODORO',c,4,1,GRY);textC(mm+':'+ss,c,16,3,WHT);textC(S.lang=='en'?'FOCUS 2/4':'SKUPIENIE 2/4',c,48,1,RED)}
/* finanse */
const FXR={EUR:4.21,USD:3.62,CHF:4.55,GBP:4.83,JPY:2.39,CZK:0.17,NOK:0.33,SEK:0.35,DKK:0.56,HUF:1.03,CAD:2.62,AUD:2.39,CNY:0.50,UAH:0.09};
const FXD={EUR:0.02,USD:-0.04,CHF:0.01,GBP:-0.03,JPY:0.01,CZK:0,NOK:-0.01,SEK:0.01,DKK:0,HUF:0.01,CAD:-0.02,AUD:0.01,CNY:0,UAH:0};
const series=(seed,n,base,amp)=>Array.from({length:n},(_,i)=>base+amp*(Math.sin(i/4+seed)*0.6+Math.sin(i/1.7+seed*2)*0.3+i/n*0.4));
function sFx(){const L4=S.fx.slice(0,one()?4:S.n==2?3:4);
  if(one()){textC(L('KURSY NBP'),32,2,1,GRY);L4.forEach((c,i)=>{const up=(FXD[c]||0)>=0;text(c+' '+(FXR[c]||0).toFixed(2),3,14+i*12,1,WHT);arrow(57,15+i*12,up,5,up?GRN:RED)});return}
  const st=S.n==2?21:16;L4.forEach((c,i)=>{const y=(S.n==2?3:1)+i*st,up=(FXD[c]||0)>=0;text(c+' '+(FXR[c]||0).toFixed(2),6,y,2,WHT);arrow(S.n==2?116:112,y+3,up,8,up?GRN:RED);if(S.n==3)text((up?'+':'')+(FXD[c]||0).toFixed(3),128,y+4,1,up?GRN:RED)});if(S.n==3)text('NBP',170,1,1,GRY)}
function chart(vals,x0,y0,x1,y1,c){const mn=Math.min(...vals),mx=Math.max(...vals),n=vals.length;for(let i=0;i<n-1;i++)line(x0+(x1-x0)*i/(n-1),y1-(y1-y0)*(vals[i]-mn)/(mx-mn||1),x0+(x1-x0)*(i+1)/(n-1),y1-(y1-y0)*(vals[i+1]-mn)/(mx-mn||1),c,1);
  for(let i=0;i<n;i++){const x=Math.round(x0+(x1-x0)*i/(n-1)),y=Math.round(y1-(y1-y0)*(vals[i]-mn)/(mx-mn||1));for(let j=y+1;j<=y1;j++)if((x+j)%2==0)px(x,j,mix(c,K,.75))}}
function fFx1(){const c=S.fx[0]||'EUR',v=FXR[c]||0,d=FXD[c]||0,up=d>=0;
  if(one()){textC(c,32,3,1,GRY);textC(v.toFixed(2),32,14,2,WHT);textC((up?'+':'')+d.toFixed(3),32,34,1,up?GRN:RED);chart(series(1,20,v,0.03),4,44,60,60,up?GRN:RED);return}
  textC(c+'/PLN',24,6,1,GRY);textC(v.toFixed(2),24,18,2,WHT);textC((up?'+':'')+d.toFixed(3),24,36,1,up?GRN:RED);chart(series(1,30,v,0.04),SPL+6,6,W-6,56,up?GRN:RED);text3('30 '+(S.lang=='en'?'DAYS':'DNI'),W-30,1,GRY)}
function fFxConv(){const c=S.fx[0]||'EUR',v=FXR[c]||0;textC('100 '+c,W/2,6,one()?1:2,GRY);textC('=',W/2,one()?20:24,1,GRY);const s=Math.round(100*v)+' ZŁ';textC(s,W/2,one()?32:34,fitK(s,3,W-4),WHT);if(!one())text3C('NBP · '+new Date().toLocaleDateString('pl-PL'),W/2,57,[100,100,108])}
const STP={'CDR':[128.4,1.2],'PKN':[63.1,-0.4],'PZU':[52.9,0.3],'PKO':[71.6,0.8],'KGH':[142.2,-1.1],'ALE':[33.4,0.5],'LPP':[16480,0.2],'AAPL.US':[231.5,0.8],'MSFT.US':[441.2,-0.3],'NVDA.US':[138.7,2.1],'TSLA.US':[352.1,-1.9]};
const stk=c=>STP[c]||[100,0];
function sStk(){text('WIG20',2,2,1,GRY);const ch='+0.9%';text(ch,W-tw(ch,1)-2,2,1,GRN);
  const segs=[];S.stk.forEach(c=>{const [p,d]=stk(c);segs.push([c,WHT],[p.toFixed(2),[200,200,200]],[(d>=0?'+':'')+d.toFixed(1)+'%',d>=0?GRN:RED],['  ',K])});
  const k=2,tot=segs.reduce((a,s)=>a+tw(s[0],k)+6*k,0);let x=W-Math.floor(t/28)%(tot+W);segs.forEach(s=>{text(s[0],x,13,k,s[1]);x+=tw(s[0],k)+6*k});
  chart(series(3,W/3|0,100,4),0,34,W-1,62,GRN)}
function fStk1(){const c=S.stk[0]||'CDR',[p,d]=stk(c),up=d>=0;
  if(one()){textC(c.replace('.US',''),32,3,1,GRY);textC(p.toFixed(1),32,14,2,WHT);textC((up?'+':'')+d.toFixed(1)+'%',32,34,1,up?GRN:RED);chart(series(5,20,p,p*0.01),4,44,60,60,up?GRN:RED);return}
  textC(c.replace('.US',''),24,6,1,GRY);textC(p.toFixed(p>999?0:1),24,18,fitK(p.toFixed(1),2,44),WHT);textC((up?'+':'')+d.toFixed(1)+'%',24,38,1,up?GRN:RED);chart(series(5,40,p,p*0.012),SPL+6,6,W-6,56,up?GRN:RED);text3(S.lang=='en'?'TODAY':'DZIŚ',W-24,1,GRY)}
function fCrypto(){const C=[['BTC',412300,2.4],['ETH',14820,-1.1],['SOL',812,3.2]].slice(0,one()?2:3);
  if(one()){C.forEach(([n,p,d],i)=>{text3(n,2,4+i*28,GRY);textC(p>9999?(p/1000).toFixed(0)+'K':String(p),36,2+i*28,1,WHT);text3((d>=0?'+':'')+d+'%',36,12+i*28,d>=0?GRN:RED);bitcoin(10+0*i,0)});return}
  const cw=W/C.length;C.forEach(([n,p,d],i)=>{const cx=cw*i+cw/2,s=p>99999?(p/1000).toFixed(0)+'K':String(p);textC(n,cx,4,1,AMB);textC(s,cx,18,fitK(s,2,cw-6),WHT);textC((d>=0?'+':'')+d+'%',cx,38,1,d>=0?GRN:RED);text3C('PLN',cx,52,GRY)})}
function bitcoin(){}
function fGold(){const p=402.15,d=1.8;
  if(one()){goldbar(14,8);textC(p.toFixed(0)+' ZŁ',32,34,1,YEL);text3C(S.lang=='en'?'PER GRAM':'ZA GRAM',32,46,GRY);text3C('+'+d+'%',32,55,GRN);return}
  goldbar(6,18);const c=RF();textC(S.lang=='en'?'GOLD NBP':'ZŁOTO NBP',c,4,1,GRY);textC(p.toFixed(2),c,16,2,YEL);textC(S.lang=='en'?'PLN / GRAM':'ZŁ / GRAM',c,36,1,WHT);textC('+'+d+'%',c,50,1,GRN)}
function goldbar(x,y){for(let j=0;j<14;j++)rect(x+6-Math.round(j*0.4),y+j,36+Math.round(j*0.8),1,mix([255,215,60],[180,130,20],j/14));rect(x+10,y+3,6,2,[255,245,180])}
function fWig(){const v=2418.6,d=0.9;text('WIG20',2,2,one()?1:1,WHT);const s=v.toFixed(1);text(s,W-tw(s,1)-2,2,1,WHT);text3('+'+d+'%',2,12,GRN);
  chart(series(7,W/2|0,v,15),2,20,W-3,58,GRN);text3('9:00',2,59,[90,90,96]);text3('17:00',W-22,59,[90,90,96])}
/* odliczanie i wydarzenia */
function evNext(e){const t0=today0(),[y,m,d]=e.d.split('-').map(Number);if(e.once)return{date:new Date(y,m-1,d),age:null};
  let n=new Date(t0.getFullYear(),m-1,d);if(n<t0)n=new Date(t0.getFullYear()+1,m-1,d);return{date:n,age:n.getFullYear()-y}}
function evList(){return S.ev.map(e=>({...e,...evNext(e)})).filter(e=>e.date>=today0()).map(e=>({...e,days:dayDiff(today0(),e.date)})).sort((a,b)=>a.days-b.days)}
const EVC={bday:[255,120,180],anniv:[235,60,80],trip:CY,event:AMB};
function evIcon(type,cx,cy,s){const c=EVC[type]||AMB;
  if(type=='bday'){rect(cx-6*s,cy,12*s,6*s,c);rect(cx-6*s,cy+2*s,12*s,1*s,WHT);for(let i=-1;i<=1;i++){rect(cx+i*4*s,cy-4*s,s,4*s,WHT);px(cx+i*4*s,cy-5*s,(Math.floor(t/300)+i)%2?YEL:AMB);if(s>1)px(cx+i*4*s+1,cy-5*s,YEL)}}
  else if(type=='anniv'){disc(cx-3*s,cy-1*s,3*s,c);disc(cx+3*s,cy-1*s,3*s,c);for(let j=0;j<6*s;j++)rect(cx-6*s+j,cy+j,12*s-2*j+1,1,c)}
  else if(type=='trip'){for(let j=0;j<9*s;j++)rect(cx-j,cy-4*s+j,2*j+1,1,j<3*s?WHT:[120,130,150])}
  else{rect(cx-5*s,cy-4*s,10*s,10*s,[40,40,48]);rect(cx-5*s,cy-4*s,10*s,3*s,c);text3C(String(new Date().getDate()),cx,cy+(s>1?1:0),WHT)}}
function evLine(e){const yrs=e.age!=null&&e.t!='event'?(e.t=='bday'?' '+e.age+(S.lang=='en'?'Y':' LAT'):' '+e.age+(S.lang=='en'?' YRS':' LAT')):'';return e.n+yrs}
function oNext(){const E=evList();if(!E.length){textC(S.lang=='en'?'NO EVENTS':'BRAK WYDARZEŃ',W/2,28,1,GRY);return}const e=E[0];
  const when=e.days==0?L('DZIŚ'):e.days==1?(S.lang=='en'?'TOMORROW':'JUTRO'):L('ZA')+' '+e.days+' '+L('DNI');
  if(one()){evIcon(e.t,32,10,1);text3C(e.n,32,24,WHT);textC(String(e.days),32,32,2,EVC[e.t]);text3C(e.days==1?L('DZIEŃ'):L('DNI'),32,52,GRY);return}
  evIcon(e.t,24,30,2);const c=RF(),w=rwF(),l1=evLine(e);textC(l1,c,6,fitK(l1,2,w),WHT);textC(when,c,30,fitK(when,2,w),EVC[e.t]);text3C(pad(e.date.getDate())+'.'+pad(e.date.getMonth()+1)+'.'+e.date.getFullYear(),c,54,GRY)}
function oList(){const E=evList().slice(0,4);if(!E.length){textC(S.lang=='en'?'NO EVENTS':'BRAK WYDARZEŃ',W/2,28,1,GRY);return}
  E.forEach((e,i)=>{const y=2+i*16,c=EVC[e.t];rect(2,y+1,3,10,c);const nm=evLine(e),d=e.days==0?L('DZIŚ'):e.days+(S.lang=='en'?'D':' DNI');
    if(one()){text3(e.n.slice(0,8),8,y+1,WHT);text3(String(e.days),64-tw3(String(e.days))-2,y+1,c);text3(pad(e.date.getDate())+'.'+pad(e.date.getMonth()+1),8,y+8,[100,100,108])}
    else{text(nm.slice(0,Math.floor((W-60)/6)),9,y+2,1,WHT);text(d,W-tw(d,1)-3,y+2,1,c)}})}
function oBday(){const E=evList().filter(e=>e.t=='bday');if(!E.length){textC(S.lang=='en'?'NO BIRTHDAYS':'BRAK URODZIN',W/2,28,1,GRY);return}const e=E[0];
  if(one()){evIcon('bday',32,12,1);text3C(e.n,32,24,WHT);textC(e.days?String(e.days):'!',32,32,2,EVC.bday);text3C(e.age+(S.lang=='en'?' Y':' LAT'),32,52,GRY);return}
  evIcon('bday',24,32,2);const c=RF(),w=rwF();textC(S.lang=='en'?'BIRTHDAY':'URODZINY',c,3,1,GRY);textC(e.n,c,14,fitK(e.n,2,w),WHT);
  textC((e.days?(L('ZA')+' '+e.days+' '+L('DNI')+' · '):'')+e.age+(S.lang=='en'?' YEARS':' LAT'),c,36,1,EVC.bday);text3C(pad(e.date.getDate())+'.'+pad(e.date.getMonth()+1),c,52,GRY)}
function oToday(){const E=evList().filter(e=>e.days==0);
  if(!E.length){const n=evList()[0];textC(S.lang=='en'?'NOTHING TODAY':'DZIŚ NIC',W/2,14,1,GRY);if(n)textC((S.lang=='en'?'NEXT: ':'NASTĘPNE: ')+n.n,W/2,32,1,WHT);return}
  const e=E[0];for(let i=0;i<S.n*10;i++){const x=(i*37+Math.floor(t/90)*(i%3+1))%W,y=(i*23+Math.floor(t/60))%H;px(x,y,[RED,YEL,GRN,CY,[255,120,180]][i%5])}
  const s1=e.t=='bday'?(S.lang=='en'?'HAPPY BIRTHDAY':'WSZYSTKIEGO NAJ'):e.t=='anniv'?(S.lang=='en'?'HAPPY ANNIVERSARY':'ROCZNICA'):L('DZIŚ');
  textC(s1,W/2,6,fitK(s1,2,W-6),EVC[e.t]);textC(evLine(e),W/2,30,fitK(evLine(e),2,W-6),WHT)}
function oTrip(){const E=evList().filter(e=>e.t=='trip');if(!E.length){textC(S.lang=='en'?'NO TRIPS':'BRAK WYJAZDÓW',W/2,28,1,GRY);return}const e=E[0];
  if(one()){evIcon('trip',32,14,1);text3C(e.n,32,26,WHT);textC(String(e.days),32,34,2,CY);text3C(L('DNI'),32,54,GRY);return}
  evIcon('trip',24,30,2);const c=RF(),w=rwF();textC(e.n,c,4,fitK(e.n,2,w),WHT);textC(String(e.days),c,22,3,CY);textC(e.days==1?L('DZIEŃ'):L('DNI'),c,47,1,GRY)}
function oWork(){const d=new Date(),wd=d.getDay(),endM=S.workEnd*60,stM=S.workStart*60,nowM=d.getHours()*60+d.getMinutes();
  if(wd==0||wd==6||nowM<stM||nowM>=endM){textC(S.lang=='en'?'AFTER WORK':'PO PRACY',W/2,16,one()?1:2,GRN);text3C((S.lang=='en'?'WORK ':'PRACA ')+S.workStart+':00-'+S.workEnd+':00',W/2,44,GRY);return}
  const left=endM-nowM,f=(nowM-stM)/(endM-stM);textC(S.lang=='en'?'END OF WORK':'DO KOŃCA PRACY',W/2,3,1,GRY);textC(Math.floor(left/60)+':'+pad(left%60),W/2,15,one()?2:3,AMB);
  rect(4,46,W-8,6,DIM);rect(4,46,Math.round((W-8)*f),6,GRN);text3(S.workStart+':00',4,56,GRY);text3(S.workEnd+':00',W-24,56,GRY)}
function oBar(){const E=evList();if(!E.length){textC(S.lang=='en'?'NO EVENTS':'BRAK WYDARZEŃ',W/2,28,1,GRY);return}const e=E[0],tot=Math.max(e.days,30),f=1-e.days/tot;
  textC(e.n,W/2,4,fitK(e.n,2,W-4),WHT);const bw=W-8;for(let i=0;i<tot&&i<bw/2;i++){}rect(4,30,bw,10,DIM);rect(4,30,Math.round(bw*f),10,EVC[e.t]);
  textC(e.days+' '+L('DNI'),W/2,46,1,EVC[e.t])}
function oEaster(){const t0=today0();let e=easter(t0.getFullYear());if(e<t0)e=easter(t0.getFullYear()+1);const days=dayDiff(t0,e);
  if(one()){egg(32,18,9);textC(S.lang=='en'?'EASTER':'WIELKANOC',32,32,1,WHT);textC(String(days),32,44,1,AMB);return}
  egg(24,32,14);const c=RF(),w=rwF(),h=S.lang=='en'?'EASTER':'WIELKANOC';textC(h,c,6,fitK(h,2,w),WHT);textC(L('ZA')+' '+days+' '+L('DNI'),c,30,1,AMB);text3C(pad(e.getDate())+'.'+pad(e.getMonth()+1)+'.'+e.getFullYear(),c,48,GRY)}
function egg(cx,cy,r){for(let y=-r;y<=r;y++){const w=Math.round(Math.sqrt(1-(y/r)**2)*r*(y<0?0.72:0.85));rect(cx-w,cy+y,2*w+1,1,Math.abs(y-2)<2?[255,120,180]:Math.abs(y+5)<2?CY:[250,230,140])}}
/* połączenie */
const NET={ch:6,mac:'34:85:18:3F:2A:7C',gw:'192.168.1.1',ping:18,rssiH:[-55,-57,-58,-56,-60,-61,-58,-57,-59,-58,-56,-57,-55,-58,-60,-62,-59,-58,-57,-58,-56,-55,-57,-58],up:93600,boots:3,chip:41,heap:178};
const rssiBars=r=>r>-55?4:r>-65?3:r>-75?2:1;
function sIp(){const ip=DEV.ip;if(one()){text3C('IP',32,6,GRY);text3C(ip,32,20,CY);text3C('DESKDOTS.LOCAL',32,36,WHT);return}
  if(S.n==3){qrDraw('http://'+ip,135,7,2)}const c=S.n==3?(0+128)/2:W/2;textC(L('ADRES'),c,4,1,GRY);textC(ip,c,18,fitK(ip,2,S.n==3?124:W-4),CY);textC('DESKDOTS.LOCAL',c,46,1,WHT)}
function sSig(){const r=NET.rssiH,last=r[r.length-1];text(L('SYGNAŁ'),2,2,1,GRY);const s=last+' DBM';text(s,W-tw(s,1)-2,2,1,WHT);
  const n=r.length,bw=(W-8)/n;r.forEach((v,i)=>{const h=Math.round((v+90)/40*36);rect(Math.round(4+i*bw),56-h,Math.max(1,Math.round(bw)-1),h,rssiBars(v)>=3?GRN:rssiBars(v)==2?AMB:RED)});text3('24H',2,58,[90,90,96])}
function sQr(){const u='http://'+DEV.ip;if(one()){qrDraw(u,7,7,2);return}qrDraw(u,7,7,2);const c=RF();textC(S.lang=='en'?'CONTROL PANEL':'PANEL STEROWANIA',c,6,fitK(S.lang=='en'?'CONTROL PANEL':'PANEL STEROWANIA',1,rwF()),AMB);text3C(S.lang=='en'?'SCAN WITH PHONE':'ZESKANUJ TELEFONEM',c,24,GRY);textC(DEV.ip,c,38,1,CY)}
function sNet(){const L5=[['SSID',DEV.net],[S.lang=='en'?'CH':'KANAŁ',NET.ch+' · 2.4 GHZ'],['MAC',NET.mac],['GW',NET.gw],['DNS','1.1.1.1']];
  L5.forEach(([a,b],i)=>{text3(a,2,2+i*12,GRY);if(one())text3(b.slice(0,9),20,2+i*12,WHT);else text(b,40,1+i*12,1,WHT)})}
function sUp(){const u=NET.up+Math.floor(t/1000)%60,d=Math.floor(u/86400),h=Math.floor(u%86400/3600),m=Math.floor(u%3600/60);
  if(one()){textC(L('CZAS PRACY'),32,3,1,GRY);textC(d+'D',32,14,2,WHT);textC(h+'H '+pad(m)+'M',32,34,1,WHT);text3C((S.lang=='en'?'BOOTS ':'RESTARTY ')+NET.boots,32,52,GRY);return}
  textC(L('CZAS PRACY'),W/2,3,1,GRY);textC(d+'D '+h+'H '+pad(m)+'M',W/2,16,fitK(d+'D '+h+'H '+pad(m)+'M',3,W-4),WHT);textC((S.lang=='en'?'RESTARTS ':'RESTARTY ')+NET.boots+(S.lang=='en'?' · LAST: POWER':' · OSTATNI: ZASILANIE'),W/2,50,1,[110,110,118])}
function sPing(){const p=NET.ping+Math.round(Math.sin(t/900)*4),ok=p<60;
  if(one()){textC('INTERNET',32,3,1,GRY);textC(p+' MS',32,16,2,ok?GRN:AMB);textC(ok?'OK':'WOLNO',32,40,1,ok?GRN:AMB);return}
  const c=W/2;textC('INTERNET',c,3,1,GRY);textC(p+' MS',c,15,3,ok?GRN:AMB);const hist=Array.from({length:40},(_,i)=>NET.ping+Math.sin((t/900)-i/3)*4);chart(hist,4,44,W-5,60,GRN)}
function sDev(){const items=[];if(S.ha)items.push(['HOME ASSISTANT',GRN,'OK']);if(S.sens)items.push([(S.lang=='en'?'SENSORS':'CZUJNIKI'),GRN,S.sens+'/'+S.sens]);
  if(!items.length){textC(S.lang=='en'?'NO DEVICES':'BRAK URZĄDZEŃ',W/2,12,1,GRY);text3C(S.lang=='en'?'PAIR IN THE WEB PANEL':'SPARUJ W PANELU WWW',W/2,32,[110,110,118]);text3C('HTTP://'+DEV.ip,W/2,44,CY);return}
  items.forEach(([n,c,v],i)=>{text(n,4,6+i*16,1,WHT);text(v,W-tw(v,1)-4,6+i*16,1,c)})}
function sChip(){if(one()){textC('ESP32-S3',32,3,1,GRY);textC(NET.chip+'°',32,15,2,NET.chip>70?RED:GRN);text3C((S.lang=='en'?'RAM ':'PAMIĘĆ ')+NET.heap+' KB',32,40,WHT);return}
  textC('ESP32-S3',W/2,3,1,GRY);textC(NET.chip+'°C',S.n==3?W/4:W/2,16,3,NET.chip>70?RED:GRN);if(S.n==3){textC((S.lang=='en'?'FREE RAM':'WOLNA PAMIĘĆ'),W*3/4,16,1,GRY);textC(NET.heap+' KB',W*3/4,30,2,WHT)}else text3C((S.lang=='en'?'FREE RAM ':'PAMIĘĆ ')+NET.heap+' KB',W/2,50,WHT)}
function sVer(){if(one()){textC(L('WERSJA'),32,4,1,GRY);text3C(DEV.ver,32,18,WHT);text3C('.1400.001',32,26,WHT);textC(S.lang=='en'?'LATEST':'AKTUALNA',32,42,1,GRN);return}
  textC('DESKDOTS',W/2,4,fitK('DESKDOTS',2,W-4),WHT);textC(L('WERSJA')+' '+DEV.ver+'.1400.001',W/2,26,fitK(L('WERSJA')+' '+DEV.ver+'.1400.001',1,W-4),AMB);textC(S.lang=='en'?'UP TO DATE':'AKTUALNA',W/2,42,1,GRN)}
/* ekran startowy – 3 style */
function sysBoot(){const st=S.bootStyle||'plain',s='DESKDOTS',k=fitK(s,one()?1:3,W-6),x=Math.round((W-tw(s,k))/2),y=one()?18:12,ph=(t%3000)/3000;
  if(st=='dots'){const tmp=new Uint8ClampedArray(buf.length),save=buf;buf=tmp;text(s,x,y,k,[245,245,245]);buf=save;
    for(let yy=0;yy<H;yy++)for(let xx=0;xx<W;xx++){const i=(yy*W+xx)*3;if(tmp[i]){const r=((xx*73+yy*131)%97)/97;if(r<ph*1.2)px(xx,yy,[245,245,245]);else if(r<ph*1.2+0.15)px((xx*17+Math.floor(t/40))%W,(yy*29+xx)%H,[90,90,96])}}}
  else if(st=='scan'){const sx=Math.floor(ph*(W+20))-10;const tmp=new Uint8ClampedArray(buf.length),save=buf;buf=tmp;text(s,x,y,k,[245,245,245]);buf=save;
    for(let yy=0;yy<H;yy++)for(let xx=0;xx<W;xx++){const i=(yy*W+xx)*3;if(tmp[i]&&xx<sx)px(xx,yy,[245,245,245])}for(let yy=0;yy<H;yy++){px(sx,yy,[255,200,60]);px(sx-1,yy,[120,90,20])}
    rect(4,y+7*k+8,10,7,[70,70,78]);rect(5,y+7*k+9,8,5,CY)}
  else if(st=='fade'){const v=Math.round(40+205*Math.min(1,ph*1.6));text(s,x,y,k,[v,v,v])}
  else text(s,x,y,k,[245,245,245]);
  if(one())text3C('BY MOWMIMEJT',W/2,y+7*k+6,GRY);else textC('BY MOWMIMEJT',W/2,y+7*k+6,1,GRY);
  rect(8,56,W-16,3,DIM);rect(8,56,Math.round((W-16)*ph),3,AMB);text3(DEV.ver,W-tw3(DEV.ver)-2,1,[90,90,96])}
