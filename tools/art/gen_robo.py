"""Packs the 3D model of the board for the small 3D engine: robo_board.bin (shape) and robo_board.jpg (its skin)."""
import json,struct,io,sys
import numpy as np
from PIL import Image
SRC=sys.argv[1] if len(sys.argv)>1 else 'board.glb'; OUT='../../main/art/'; AT=1024
b=open(SRC,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; g=json.loads(b[20:20+n]); bn=b[28+n:]
def acc(i):
    a=g['accessors'][i]; v=g['bufferViews'][a['bufferView']]; t={5126:'<f4',5123:'<u2',5125:'<u4'}[a['componentType']]; k={'VEC3':3,'VEC2':2,'SCALAR':1}[a['type']]
    return np.frombuffer(bn,t,a['count']*k,v.get('byteOffset',0)).reshape(-1,k)
V=[];
for p in g['meshes'][0]['primitives']:
    m=['board','metal','glass','screen'].index(g['materials'][p['material']]['name']); at=p['attributes']
    P,N,U=acc(at['POSITION'])*1000,acc(at['NORMAL']),acc(at['TEXCOORD_0']); I=acc(p['indices']).reshape(-1)
    P=np.stack([53.58-P[:,0],30-P[:,1],-3.1-P[:,2]],1); N=-N            # board millimetres: x right, y down, z up, seen from the back
    a=np.hstack([P,N,U,np.full((len(P),1),m)]).astype(np.float64)[I].reshape(-1,3,9); V.append(a)
T=list(np.concatenate(V)); out=[]
while T:                                                               # big faces in small pieces: then the skin needs no perspective correction
    t=T.pop(); e=[np.linalg.norm(t[i,:3]-t[(i+1)%3,:3]) for i in range(3)]; i=int(np.argmax(e))
    if e[i]<=9: out.append(t); continue
    j,k=(i+1)%3,(i+2)%3; mid=(t[i]+t[j])/2; T.append(np.array([t[i],mid,t[k]])); T.append(np.array([mid,t[j],t[k]]))
A=np.array(out); q=np.zeros((len(A)*3,9),np.int64); F=A.reshape(-1,9)
q[:,:3]=np.round(F[:,:3]*256); q[:,3:6]=np.round(F[:,3:6]*127); q[:,6:8]=np.clip(np.round(F[:,6:8]*AT*16),0,AT*16-1); q[:,8]=F[:,8]
u,ix=np.unique(q,axis=0,return_inverse=True); ix=ix.reshape(-1,3); ix=ix[(ix[:,0]!=ix[:,1])&(ix[:,1]!=ix[:,2])&(ix[:,0]!=ix[:,2])]
c=u[ix][:,:,:3].mean(1)/256                                          # near each other in memory when near each other on the board: kind to the cache
h=np.where(c[:,2]>1.2,0,np.where(c[:,2]>.05,1,np.where(c[:,2]>-1,2,3))); ty=np.floor((c[:,1]+8)/8).astype(int); tx=np.floor((c[:,0]+12)/8).astype(int)
ix=ix[np.lexsort((np.where(ty%2,-tx,tx),ty,h))]
first=np.full(len(u),-1); k=0; order=[]
for i in ix.reshape(-1):
    if first[i]<0: first[i]=k; k+=1; order.append(i)
u=u[order]; ix=first[ix]
assert len(u)<65536 and abs(u[:,:3]).max()<32768,(len(u),abs(u[:,:3]).max())
def pack(u,ix):
    v=np.zeros(len(u),dtype=[('p','<i2',3),('n','i1',3),('m','u1'),('t','<u2',2)]); v['p']=u[:,:3]; v['n']=u[:,3:6]; v['m']=u[:,8]; v['t']=u[:,6:8]
    return struct.pack('<4I',0x33524F42,len(u),len(ix),AT)+v.tobytes()+ix.astype('<u2').tobytes()
import subprocess                                                       # gcc -O3 -march=native -ffast-math see.c -o /tmp/see -lm
open('/tmp/all.bin','wb').write(pack(u,ix)); print(subprocess.run(['/tmp/see','/tmp/all.bin','/tmp/mask'],capture_output=True,text=True,check=True).stdout.strip())
ix=ix[np.fromfile('/tmp/mask',np.uint8)>0]; used=np.unique(ix); new=np.full(len(u),-1); new[used]=np.arange(len(used)); u=u[used]; ix=new[ix]       # order is kept
import zlib; raw=pack(u,ix); open(OUT+'robo_board.bin','wb').write(struct.pack('<I',len(raw))+zlib.compress(raw,9))
iv=g['bufferViews'][g['images'][0]['bufferView']]; im=Image.open(io.BytesIO(bn[iv.get('byteOffset',0):][:iv['byteLength']])).convert('RGB').resize((AT,AT),Image.LANCZOS)
im.save(OUT+'robo_board.jpg',quality=88,subsampling=0,optimize=True)
import os; print(len(u),'points',len(ix),'faces',[os.path.getsize(OUT+f) for f in ('robo_board.bin','robo_board.jpg')])
