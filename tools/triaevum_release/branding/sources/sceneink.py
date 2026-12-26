import sys, numpy as np
from PIL import Image, ImageFilter
b,out=sys.argv[1],sys.argv[2]; tint=np.array({"blue":(.42,.80,1),"red":(1,.40,.34)}.get(sys.argv[3] if len(sys.argv)>3 else "",(1,.74,.36))); c=Image.open(b+'_c.png').convert('RGB'); k=c.width/1672; i=np.asarray(Image.open(b+'_i.png').convert('RGB')).astype(int)
e=np.zeros(i.shape[:2],bool); d=np.abs(i[1:]-i[:-1]).max(-1)>10; e[1:]|=d; d=np.abs(i[:,1:]-i[:,:-1]).max(-1)>10; e[:,1:]|=d
bare=(i[...,1]>250)&(i[...,0]<5)&(i[...,2]<5)   # pure light: no line round it
e&=~np.asarray(Image.fromarray((bare*255).astype('u1')).filter(ImageFilter.MaxFilter(5))).astype(bool)
odd=lambda v:max(1,int(v)//2*2+1)
E=Image.fromarray((e*255).astype('u1')).filter(ImageFilter.MaxFilter(odd(1.6*k))).filter(ImageFilter.GaussianBlur(.5*k))
p=np.asarray(c.filter(ImageFilter.MedianFilter(3)).filter(ImageFilter.UnsharpMask(3*k,60,2)))/255.
g=p.mean(-1,keepdims=True); p=np.clip(g+(p-g)*1.15,0,1); l=np.asarray(E)[...,None]/255.*.85; p=p*(1-l)+np.array((14,10,10))/255.*l
H,W=p.shape[:2]; y,x=np.mgrid[0:H,0:W]; r=np.hypot((x-.77*W)/W,(y-.45*H)/W)
# the light spreads through the air, the edges and the left sink into the night
glow=np.exp(-(r/.075)**2)*.16+np.exp(-(r/.20)**2)*.16; p=1-(1-p)*(1-glow[...,None]*tint)
dark=np.clip(1.08-.80*np.clip(r-.14,0,1)**.9,.36,1); p=p*dark[...,None]*(1-(1-dark[...,None])*np.array((.18,.10,-.05)))
Image.fromarray((np.clip(p,0,1)*255).astype('u1')).resize((1672,941),Image.LANCZOS).save(out,quality=94)
