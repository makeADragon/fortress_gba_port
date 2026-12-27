#!/usr/bin/env python3
import sys,json,math
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from extract_ics import parse_ics,frame_image
from PIL import Image,ImageDraw
SRC=Path('analysis/original-resources'); OUT=Path('analysis/catalog'); OUT.mkdir(exist_ok=True,parents=True)
META={a['name']:a for a in json.load(open('analysis/assets-meta.json'))['assets']}
_cache={}
def get(name,fi=0,rgba=True):
 k=(name,fi,rgba)
 if k in _cache:return _cache[k]
 fs=parse_ics((SRC/name).read_bytes()); fr=fs[fi%len(fs)]; im=frame_image(fr,'bgr').convert('RGBA')
 if rgba and fr['keyflag']:
  key=fr['key']; kc=((key>>16)&255,(key>>8)&255,key&255,255)
  pix=im.load()
  # replace exact key with transparency, fast via mask
  import numpy as np
  a=np.array(im); m=(a[:,:,0]==kc[0])&(a[:,:,1]==kc[1])&(a[:,:,2]==kc[2]); a[m,3]=0; im=Image.fromarray(a)
 _cache[k]=im; return im
def checker(w,h,c1=(62,68,82),c2=(48,54,68),s=12):
 im=Image.new('RGBA',(w,h),c1+(255,)); d=ImageDraw.Draw(im)
 for y in range(0,h,s):
  for x in range(0,w,s):
   if (x//s+y//s)%2: d.rectangle((x,y,x+s-1,y+s-1),fill=c2+(255,))
 return im
def sheet(title,names,cell=(340,270),cols=4,maxrows=None,frame=0,opaque=False,scale_mode='fit'):
 names=names[:cols*maxrows] if maxrows else names
 rows=math.ceil(len(names)/cols); W=cols*cell[0]; H=rows*cell[1]; sh=Image.new('RGB',(W,H),(20,22,28)); d=ImageDraw.Draw(sh)
 for i,name in enumerate(names):
  im=get(name,frame,not opaque).convert('RGBA'); avail=(cell[0]-10,cell[1]-28)
  if scale_mode=='fit':
   r=min(avail[0]/im.width,avail[1]/im.height,4 if max(im.size)<100 else 1)
   if im.width>640 or im.height>480: r=min(avail[0]/im.width,avail[1]/im.height)
   nw=max(1,int(im.width*r)); nh=max(1,int(im.height*r)); im=im.resize((nw,nh),Image.Resampling.NEAREST if r>=1 else Image.Resampling.LANCZOS)
  elif scale_mode=='center':
   r=min(avail[0]/im.width,avail[1]/im.height); nw=max(1,int(im.width*r)); nh=max(1,int(im.height*r)); im=im.resize((nw,nh),Image.Resampling.NEAREST if r>=1 else Image.Resampling.LANCZOS)
  x=(i%cols)*cell[0]+(cell[0]-im.width)//2; y=(i//cols)*cell[1]+5+(avail[1]-im.height)//2
  if not opaque:
   bg=checker(im.width,im.height); bg.alpha_composite(im); im=bg
  sh.paste(im.convert('RGB'),(x,y)); m=META[name]; d.text(((i%cols)*cell[0]+6,(i//cols)*cell[1]+cell[1]-20),f"{name} {m['dims'][0]}x{m['dims'][1]} f{m['frames']}",fill=(230,230,240))
 sh.save(OUT/title); print(title,len(names),sh.size)
if __name__=='__main__':
 A=json.load(open('analysis/assets-meta.json'))['assets']
 screens=[a['name'] for a in A if a['dims']==[320,240]]
 sheet('screens-320x240.png',screens,cell=(324,268),cols=4)
 bgs=[a['name'] for a in A if a['dims']==[760,480]]
 sheet('backgrounds-760x480.png',bgs,cell=(480,330),cols=3,opaque=True)
 mids=[a['name'] for a in A if a['dims'] in ([260,116],[262,118],[320,93],[320,480],[320,720],[640,240],[304,173],[136,187])]
 sheet('misc-large-opaque.png',mids,cell=(260,260),cols=5,opaque=True)
 bars=[a['name'] for a in A if a['dims'][0]==320 and a['dims'][1]==56]
 sheet('bars-320x56.png',bars,cell=(330,80),cols=2)
 wide=[a['name'] for a in A if a['dims'][0]==1200]
 sheet('terrain-1200.png',wide,cell=(490,180),cols=3)
