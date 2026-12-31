import os,sys,numpy as np, csg as m3d
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import drewniany as o, zlozenie_d as Z, stepload as SL
def place(m,M):
  V=m.to_mesh();p=np.asarray(V.vert_properties)[:,:3];q=(np.c_[p,np.ones(len(p))]@M.T)[:,:3]
  return m3d.Manifold(m3d.Mesh(vert_properties=q.astype(np.float32),tri_verts=np.asarray(V.tri_verts).astype(np.uint32)))
def hullstep(st,M):  # bounding pieces of STEP model as convex hull chunks (coarse): use mesh hull per face cluster -> use bbox boxes on grid
  V,F=SL.mesh(SL.load(Z.DL+st),0.3)
  # voxelize to 1mm boxes
  q=np.round(V).astype(int);u=np.unique(q,axis=0)
  return None,V
S=o.shell();C=o.back_cover()
parts={}
for k in range(o.NP+1): parts[f'bar{k}']=o.bar(k)
parts['plexi']=o.plexi(); parts['tape']=o.tape()
for i in range(o.NP): parts[f'panel{i}']=o.panel(i)
for i,x in enumerate(o.BASE_X): parts[f'base{i}']=o.base().translate([x,0,0])
parts['mpb']=o.mp_bracket(); parts['comb']=o.comb(); parts['chfoam']=o.chamber_foam()
for xb in o.SPLITS:
  for y in (o.TOPB_YC,o.CHB_YC): parts[f'dowel{int(xb)}_{int(y)}']=o.dowel().translate([xb,y,o.BAR_Z[0]+2.5])
for i,p in enumerate(o.button_pins()): parts[f'pin{i}']=p
for n,st,(w,h,t,comp),M,lab in Z.BOARDS:
  if st is None: parts['B_'+n]=place(Z.box_board(w,h,t,comp,lab),M)
  else:
    V,F=SL.mesh(SL.load(Z.DL+st),0.3);q=(np.c_[V,np.ones(len(V))]@M.T)[:,:3]
    # coarse: convex hull of board outline -> use hull of all verts (over-conservative) split in 4 quadrants
    ms=[]
    lo,hi=V.min(0),V.max(0);xs=np.linspace(lo[0],hi[0],13);ys=np.linspace(lo[1],hi[1],13)
    for a in range(12):
      for b in range(12):
        sel=(V[:,0]>=xs[a]-0.01)&(V[:,0]<=xs[a+1]+0.01)&(V[:,1]>=ys[b]-0.01)&(V[:,1]<=ys[b+1]+0.01)
        if sel.sum()>3: ms.append(m3d.Manifold.hull_points(q[sel].tolist()))
    parts['B_'+n]=m3d.Manifold.batch_boolean(ms,m3d.OpType.Add)
for n,m in o.frame_boards().items(): parts[n]=m
for i,x in enumerate(o.BASE_X): parts[f'steel{i}']=o.steel().translate([x,0,0])
for n,m in Z.plugs(): parts['W_'+n]=m
for i,m in enumerate(o.air_hardware()): parts[f'S_{i}']=m
names=list(parts)
def iv(a,b): return (a^b).volume()
print('--- static vs shell / cover')
for n in names:
  v1=iv(parts[n],S);v2=iv(parts[n],C)
  if v1>0.5 or v2>0.5: print(n,'shell',round(v1,1),'cover',round(v2,1))
print('--- pairwise')
for i,a in enumerate(names):
  for b in names[i+1:]:
    v=iv(parts[a],parts[b])
    if v>0.5: print(a,b,round(v,1))
print('--- insertion paths (sweep toward +z to D+5) vs shell')
def sweep(m):
  return m3d.Manifold.batch_hull([m,m.translate([0,0,o.D+5])]) if False else None
for n in names:
  if n.startswith(('panel','bar','B_SCD','B_BME','B_SHT','B_LD','mpb','comb')):
    m=parts[n];bb=m.bounding_box()
    # extrude its xy-silhouette along z: approximate by union of translated copies
    tr=[m.translate([0,0,dz]) for dz in np.arange(0,o.D-bb[2]+4,1.0)]
    sw=m3d.Manifold.batch_boolean(tr,m3d.OpType.Add)
    v=iv(sw,S)
    if v>0.5: print('PATH',n,round(v,1))
print('--- przewody')
PP=dict(parts); PP['shell']=S; PP['cover']=C
for n,_,pts in Z.CABLES:
  t=Z.tube(pts,0.9)
  for q,pm in PP.items():
    if q.startswith('B_'): continue
    v=iv(t,pm)
    if v>0.3: print(n,q,round(v,1),[round(x) for x in (t^pm).bounding_box()])
for n,pts in Z.RIBBONS:
  t=Z.ribbon(pts)
  for q,pm in PP.items():
    if q.startswith(('B_','panel')): continue
    v=iv(t,pm)
    if v>0.3: print(n,q,round(v,1))
print('done')

print('--- wsuwanie korpusu w ramę od tyłu')
F=m3d.Manifold.batch_boolean(list(o.frame_boards().values()),m3d.OpType.Add); lo=S.bounding_box(); print('luz do ramy', round(o.WG,2), 'korpus', [round(v,2) for v in lo], 'kolizja', round((F^(S+C)).volume(),2))
print('--- wkładanie popychaczy od środka (przed grzebieniem i płytką)')
A=[S,F]+[parts[f'bar{k}'] for k in range(o.NP+1)]+[parts[f'panel{i}'] for i in range(o.NP)]
for i,p in enumerate(o.button_pins()):
    x1=p.bounding_box()[3]; need=x1-(o.W-o.WALL)+0.5
    for d in np.arange(0,need+1,1.0):
        v=sum(iv(p.translate([-d,0,0]),a) for a in A)
        if v>0.3: print('popychacz',i,'przesuniecie',d,round(v,1))
    print('popychacz',i,'cofnięcie',round(need,1),'mm ok')
