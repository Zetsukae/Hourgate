import sys, numpy as np
from PIL import Image, ImageFilter
b,out,thick=sys.argv[1],sys.argv[2],int(sys.argv[3]) if len(sys.argv)>3 else 5
Z=2048; c=Image.open(b+'_c.png').convert('RGBA').resize((Z,Z),Image.LANCZOS); i=np.asarray(Image.open(b+'_i.png').convert('RGBA')).astype(int)
e=np.zeros((Z,Z),bool)
d=np.abs(i[1:]-i[:-1]).max(-1)>10; e[1:]|=d; d=np.abs(i[:,1:]-i[:,:-1]).max(-1)>10; e[:,1:]|=d
bare=(i[...,1]>250)&(i[...,0]<5)&(i[...,2]<5)   # pure light: no line round it
e&=~np.asarray(Image.fromarray((bare*255).astype('u1')).filter(ImageFilter.MaxFilter(9))).astype(bool)
E=Image.fromarray((e*255).astype('u1')).filter(ImageFilter.MaxFilter(thick)).filter(ImageFilter.GaussianBlur(1.3))
a=np.asarray(c)[...,3]/255.; rgb=np.asarray(c)[...,:3]/255.
# as if painted: flatten the tiny noise, more contrast, richer colour
p=np.asarray(Image.fromarray((rgb*255).astype('u1')).filter(ImageFilter.MedianFilter(5)).filter(ImageFilter.UnsharpMask(9,70,2)))/255.
g=p.mean(-1,keepdims=True); p=np.clip(g+(p-g)*1.18,0,1); p=np.clip(p+(p-.5)*.16*(4*p*(1-p)),0,1)
br=np.clip((rgb[...,0]-.93)/.07*(rgb[...,1]>.7),0,1)[...,None]*rgb*a[...,None]
bl=np.asarray(Image.fromarray((br*255).astype('u1')).filter(ImageFilter.GaussianBlur(60)))/255.
l=np.asarray(E)[...,None]/255.*.9; ink=np.array((22,13,8))/255.
p=p*(1-l)+ink*l; p=1-(1-p)*(1-bl*.5)
sil=Image.fromarray((np.maximum(a,0)*255).astype('u1')).filter(ImageFilter.MaxFilter(17)).filter(ImageFilter.GaussianBlur(1.5)); s=np.asarray(sil)/255.
rgbo=(p*a[...,None]+ink*(1-a[...,None])); Image.fromarray((np.dstack([rgbo,np.maximum(s,a)])*255).astype('u1'),'RGBA').resize((1024,1024),Image.LANCZOS).save(out)
