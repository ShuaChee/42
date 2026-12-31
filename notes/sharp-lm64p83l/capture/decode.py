import numpy as np
from PIL import Image
a=np.fromfile('logic-1-1',np.uint8).astype(int);T=1000/24
b=lambda k:(a>>k)&1
def ed(v,d): return np.flatnonzero(np.diff(v)==d)+1
cp1,cp2,s=b(4),b(5),b(6)
f2=ed(cp2,-1);r2=ed(cp2,1);f1=ed(cp1,-1);r1=ed(cp1,1);fs=ed(s,-1);rs=ed(s,1)
print('CP2 per line',np.unique(np.searchsorted(f2,f1[1:])-np.searchsorted(f2,f1[:-1]),return_counts=True))
g=np.diff(f2);print('CP2 period samples',np.unique(g,return_counts=True))
print('CP1 width ns',np.unique(f1[1:]-r1[:len(f1)-1])*T if r1[0]>f1[0] else np.unique(f1-r1[:len(f1)])*T,'overlap CP1&CP2',int((cp1&cp2).sum()))
fr=[i for i,x in enumerate(f1) if s[x-1]==1];print('S lines idx',fr,'lines/frame',np.diff(fr))
for i in fr:
    x=f1[i];rr=rs[rs<x];ff=fs[fs>=x]
    print('S setup ns',(x-rr[-1])*T if len(rr) else None,'hold ns',(ff[0]-x)*T if len(ff) else None)
data=a&15
# setup/hold of data at CP2 falling
ch=np.flatnonzero(np.diff(data)!=0)+1
i=np.searchsorted(ch,f2,'right');mid=(i>0)&(i<len(ch))
prev=f2[mid]-ch[i[mid]-1];nxt=ch[i[mid]]-f2[mid]
print('data setup min ns',prev.min()*T,'hold min ns',nxt.min()*T)
W,H=640,240
def tp(x,y):
    if x<2 or x>=W-2 or y<2 or y>=H-2:return 1
    if x<320:return ((x//40)+(y//40))&1
    if y<60:return x&1
    if y<120:return (x>>1)&1
    if y<180:return (x>>2)&1
    return int((x-320)<(y-180)*5)
exp=np.array([[tp(x,y) for x in range(W)] for y in range(H)])
sc=[]
for k in range(len(fr)-1):
    img=np.zeros((H,W),int);ok=True
    for y in range(H):
        L=fr[k]+y
        if L==0: ok=False;continue
        c=f2[(f2>f1[L-1])&(f2<f1[L])]
        if len(c)!=160: ok=False;print('bad line',y,len(c));continue
        n=data[c-1]
        for q in range(4): img[y,q::4]=(n>>(3-q))&1
    print('frame',k,'complete',ok,'wrong pixels',int((img!=exp).sum()));last=img
Image.fromarray((last*255).astype(np.uint8)).save('decoded.png')
