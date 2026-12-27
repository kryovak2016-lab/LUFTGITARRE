# brings the renders to the plugin: python3 assets.py RENDERDIR  (off.png on.png front0.png front1.png sel0..4.png)
import sys,os
from PIL import Image,ImageFilter,ImageChops
import numpy as np
D,O=sys.argv[1],os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../res/gui');os.makedirs(O,exist_ok=True)
off=Image.open(D+'/off.png').convert('RGB');on=Image.open(D+'/on.png').convert('RGB')
for im,n in ((off,'off_r'),(on,'on_r')):      # the right part rendered again: python3 guitar.py 1800 40 on_r.png 850,110,1975,860
    if os.path.exists(f'{D}/{n}.png'): r=Image.open(f'{D}/{n}.png').convert('RGB');k=Image.new('L',r.size,255);k.paste(Image.linear_gradient('L').rotate(90).resize((30,r.size[1])),(0,0));im.paste(r,(1200,0),k)
# the light around the glass, as an eye or a lens sees it: only what the sign itself emits
a=np.asarray(on,float)-np.asarray(off,float);lum=np.clip(a.max(2)-90,0,None);lum[:,:1820]=0
src=Image.fromarray(np.clip(lum*1.6,0,255).astype('uint8'));w,h=src.size;halo=np.zeros((h,w))
for r,g in ((7,.55),(20,.50),(54,.50),(120,.46)): s=max(1,r//6);q=src.resize((w//s,h//s),Image.BOX).filter(ImageFilter.GaussianBlur(r/s)).resize((w,h),Image.BICUBIC);halo+=np.asarray(q,float)/255*g
halo=np.clip(halo,0,1)[...,None]*np.array([96,255,190.])
b=np.asarray(on,float);b=255-(255-b)*(255-halo)/255;on=Image.fromarray(np.clip(b,0,255).astype('uint8'))
off.save(O+'/guitar.jpg',quality=93,subsampling=0);on.save(O+'/guitar_on.jpg',quality=93,subsampling=0)
f0=Image.open(D+'/front0.png').convert('RGB');f1=Image.open(D+'/front1.png').convert('RGB')
def words(im):      # no speck of dust where a word stands: it would read as a full stop
    for x0,y0,x1,y1 in ((606,630,1062,664),(150,784,206,802),(400,784,474,802),(610,784,682,802),(936,784,980,802),(1290,784,1354,802),(30,906,1470,928),(300,634,572,658)):
        b=tuple(int(2*v) for v in (x0,y0-600,x1,y1-600));c=im.crop(b);m=c.filter(ImageFilter.MedianFilter(13));k=np.asarray(c.convert('L'),float)-np.asarray(m.convert('L'),float)>7;k=Image.fromarray((k*255).astype('uint8')).filter(ImageFilter.MaxFilter(5)).filter(ImageFilter.GaussianBlur(1));im.paste(m,b[:2],k)
words(f0);words(f1);f0.save(O+'/front.jpg',quality=93,subsampling=0);f1.save(O+'/front_on.jpg',quality=93,subsampling=0)
for i in range(5):      # the switch: its edges fade into the picture beneath
    s=Image.open(f'{D}/sel{i}.png').convert('RGB');w,h=s.size;y,x=np.mgrid[0:h,0:w];e=np.minimum(np.minimum(x,w-1-x),np.minimum(y,h-1-y));al=np.clip(e/14,0,1);Image.fromarray(np.dstack([np.asarray(s),(al*255).astype('uint8')])).save(f'{O}/sel{i}.png')
print({n:os.path.getsize(O+'/'+n)//1000 for n in sorted(os.listdir(O))})
