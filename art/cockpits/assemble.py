import sys,struct,io,numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter
D=''
NOM={'jeep':'roues','char':'char','helico':'helico','apache':'apache','avion':'avion'}
def direction(k,T):
    g=(np.arange(T)+.5)/T*2-1; x,y=np.meshgrid(g,-g); o=np.ones_like(x)
    z={'f':y,'g':y,'d':y,'a':y,'h':o,'b':-o}[k]; h=np.sqrt(x*x+1) if k in 'fgda' else np.hypot(x,y); return np.degrees(np.arctan2(z,h))
for n in sys.argv[1:]:
    out=[]
    for k in 'fgdahb':
        try: im=Image.open(f'{D}r/{n}-{k}.png').convert('RGBA')
        except FileNotFoundError: out.append(b''); print(n,k,'absente'); continue
        a=np.asarray(im).astype(np.float32)/255; al=a[...,3]; pm=a[...,:3]*al[...,None]
        # les vitres sont bruitées par le calcul : lissées à part
        m=(gaussian_filter(al,1.5)<.42).astype(np.float32); s=im.width/300; w=gaussian_filter(m,s)+1e-4
        la=gaussian_filter(al*m,s)/w; lp=np.stack([gaussian_filter(pm[...,i]*m,s)/w for i in range(3)],-1)
        clair=1 if n in('helico','avion') else .45   # vitres plus propres : on doit voir dehors
        la=la*clair; lp=lp*clair
        al=np.where(m>0,la,al); pm=np.where(m[...,None]>0,lp,pm); al=np.where(al<.012,0,al)
        rgb=np.clip(pm/np.maximum(al,1e-3)[...,None],0,1)
        if n in('helico','avion','apache'):   # plancher semi-transparent
            e=direction(k,im.width); al=al*(1-.62*np.clip((-e-27)/14,0,1))
        i2=Image.fromarray((np.dstack([rgb,al])*255+.5).astype(np.uint8)); b=io.BytesIO(); i2.save(b,'WEBP',quality=82,alpha_quality=80,method=4); out.append(b.getvalue()); print(n,k,im.width,len(b.getvalue())>>10,'Ko')
    f='../../play/web/cockpit-'+NOM[n]+'.bin'; open(f,'wb').write(struct.pack('<I',len(out))+b''.join(struct.pack('<I',len(b)) for b in out)+b''.join(out))
