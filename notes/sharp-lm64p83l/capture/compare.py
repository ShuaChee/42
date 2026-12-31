import numpy as np
a=np.fromfile('hw221/logic-1-1',np.uint8).astype(int); o=np.fromfile('esp32/logic-1-1',np.uint8).astype(int)
b=lambda x,k:(x>>k)&1
n=len(a)
# reference line/frame timing from the good capture
f=np.flatnonzero(np.diff(b(o,6))==-1)+1; P=(f[-1]-f[0])/(len(f)-1); print('frame samples',P)
P=int(round(P)); ref=o[f[0]:f[0]+P]
# align via FFT circular correlation on all 7 bits
seg=a[:P]
best=None
for k in range(6):
    if k==5: continue
    x=np.fft.rfft(b(seg,k)-b(seg,k).mean());y=np.fft.rfft(b(ref,k)-b(ref,k).mean())
    c=np.fft.irfft(x*np.conj(y),P);s=int(c.argmax());print('bit',k,'shift',s,'corr %.3f'%(c.max()/ (P*b(seg,k).std()*b(ref,k).std()+1e-9)))
    if best is None or c.max()/(b(seg,k).std()+1e-9)>best[0]: best=(c.max()/(b(seg,k).std()+1e-9),s)
s=best[1]; r=np.roll(ref,s)
# fine check with CP2
fine=max(range(-12,13),key=lambda d:(b(seg,5)==np.roll(b(r,5),d)).mean()); r=np.roll(r,fine);print('fine',fine)
names=['DU0','DU1','DU2','DU3','CP1','CP2','S']
for k in range(7):
    A,R=b(seg,k),b(r,k);print(names[k],'agree %.3f'%(A==R).mean(),'P(out=1|in=0) %.3f'%A[R==0].mean(),'P(out=0|in=1) %.3f'%(1-A[R==1]).mean())
C=np.corrcoef(np.array([b(a,k) for k in range(7)]));print(np.round(C,2))
def show(x,i,L=150):
    for k in range(7): print('%4s'%names[k],''.join('#' if v else '_' for v in b(x[i:i+L],k)))
for i in (3000,60000,200000):
    print('--- in',i);show(r,i);print('--- out');show(seg,i)
print('=== S out high vs input data nibble')
R=r&15; stable=np.ones(P,bool)
for d in range(-6,7): stable&=(np.roll(R,d)==R)
cp=b(r,4)|b(r,6)
for v in range(16):
    m=stable&(R==v)&(cp==0)
    if m.sum()>50: print(format(v,'04b'),'n',m.sum(),'S high %.3f'%b(seg,6)[m].mean(),'CP1 high %.3f'%b(seg,4)[m].mean(),'data out==in %.3f'%((seg[m]&15)==v).mean())
print('=== bad state')
bad=(seg&127)==127
z=(r&127&~32)==0
e=np.diff(bad.astype(int));st=np.flatnonzero(e==1)+1;en=np.flatnonzero(e==-1)+1
en=en[en>st[0]];L=en[:len(st)]-st[:len(en)]
print('all-high runs',len(L),'median ns',np.median(L)*41.7,'max us',L.max()*.0417,'share while in=0: %.3f'%bad[z].mean(),'while in!=0: %.3f'%bad[~z].mean())
