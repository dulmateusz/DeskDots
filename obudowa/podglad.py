import obudowa as o, numpy as np, math
from PIL import Image, ImageDraw, ImageFont
seg, jn, el, er, ft = o.segment(), o.joiner(), o.endcap(), o.endcap(True), o.foot()
def assembly(n):
    D=[]
    for i in range(n): D.append((seg.translate([i*o.TW,0,0]),(70,70,76)))
    for i in range(1,n): D.append((jn.translate([i*o.TW-16,0,o.D]),(242,184,0)))
    D.append((el,(55,55,60))); D.append((er.translate([n*o.TW,0,0]),(55,55,60)))
    for i in range(n): D.append((o.box(i*o.TW+0.15,o.WALL+0.2,o.LIP_T+0.05,(i+1)*o.TW-0.15,o.H-o.WALL-0.2,o.LIP_T+o.PANEL_T),(18,18,20)))
    A=math.radians(-o.TILT); zc=o.D/2
    py=-zc*math.sin(A); pz=zc*math.cos(A)
    P=[(m.rotate([-o.TILT,0,0]).translate([0,5-py,34-pz]),c) for m,c in D]
    for x in ([o.TW/2] if n==1 else [45,n*o.TW-45]): P.append((ft.translate([x,0,0]),(120,120,128)))
    return P
def render(parts, az, el_, Wpx=760, Hpx=430):
    V=[];T=[];C=[]
    off=0
    for m,c in parts:
        me=m.to_mesh(); v=np.array(me.vert_properties)[:,:3]; t=np.array(me.tri_verts)
        V.append(v); T.append(t+off); C+= [c]*len(t); off+=len(v)
    V=np.vstack(V); T=np.vstack(T); C=np.array(C,float)
    # świat: x szer., y wys., z głęb. (przód z=0). Kamera: obrót wokół y o az, potem pochylenie el
    a=math.radians(az); e=math.radians(el_)
    Ry=np.array([[math.cos(a),0,math.sin(a)],[0,1,0],[-math.sin(a),0,math.cos(a)]])
    Rx=np.array([[1,0,0],[0,math.cos(e),-math.sin(e)],[0,math.sin(e),math.cos(e)]])
    R=Rx@Ry; P=(V-V.mean(0))@R.T   # kamera patrzy w +z (z = głębia)
    tri=P[T]; n=np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0]); nl=np.linalg.norm(n,axis=1)+1e-9; n/=nl[:,None]
    light=np.array([-0.4,0.6,-0.7]); light/=np.linalg.norm(light)
    sh=0.45+0.55*np.abs(n@light)
    span=max(np.ptp(P[:,0])/(Wpx-40), np.ptp(P[:,1])/(Hpx-40))
    xy=np.column_stack([(P[:,0]-P[:,0].min())/span+20, (P[:,1].max()-P[:,1])/span+20])
    xy[:,0]+= (Wpx-40-np.ptp(P[:,0])/span)/2; xy[:,1]+=(Hpx-40-np.ptp(P[:,1])/span)/2
    zb=np.full((Hpx,Wpx),np.inf); img=np.full((Hpx,Wpx,3),255.0)
    for k in range(len(T)):
        p=xy[T[k]]; z=P[T[k],2]
        x0,y0=np.floor(p.min(0)).astype(int); x1,y1=np.ceil(p.max(0)).astype(int)
        x0=max(x0,0);y0=max(y0,0);x1=min(x1,Wpx-1);y1=min(y1,Hpx-1)
        if x1<x0 or y1<y0: continue
        gx,gy=np.meshgrid(np.arange(x0,x1+1)+.5,np.arange(y0,y1+1)+.5)
        d=(p[1,1]-p[2,1])*(p[0,0]-p[2,0])+(p[2,0]-p[1,0])*(p[0,1]-p[2,1])
        if abs(d)<1e-9: continue
        w0=((p[1,1]-p[2,1])*(gx-p[2,0])+(p[2,0]-p[1,0])*(gy-p[2,1]))/d
        w1=((p[2,1]-p[0,1])*(gx-p[2,0])+(p[0,0]-p[2,0])*(gy-p[2,1]))/d
        w2=1-w0-w1; msk=(w0>=-1e-6)&(w1>=-1e-6)&(w2>=-1e-6)
        if not msk.any(): continue
        zz=w0*z[0]+w1*z[1]+w2*z[2]
        sub=zb[y0:y1+1,x0:x1+1]; upd=msk&(zz<sub)
        sub[upd]=zz[upd]; img[y0:y1+1,x0:x1+1][upd]=C[k]*sh[k]
    return Image.fromarray(img.clip(0,255).astype(np.uint8))
out=Image.new('RGB',(1560,1400),'white'); dr=ImageDraw.Draw(out)
try: f=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',22)
except: f=None
for k,n in enumerate((1,2,3)):
    W=n*o.TW+6
    for j,(az,e,t) in enumerate(((-28,-22,'przód'),(152,-22,'tył'))):
        im=render(assembly(n),az,e); out.paste(im,(j*780+10,k*460+30))
        dr.text((j*780+30,k*460+8),f'{n} panel{"e" if n>1 else ""} – {t} · {W:.0f} × {o.H:.0f} mm (bez podstawek)',fill=(30,30,30),font=f)
out.save('podglad_obudow.png')
