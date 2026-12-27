#!/usr/bin/env python3
"""Convert authentic Fortress2 Blue Arcade assets into GBA Mode-3 RGB555 blobs."""
from pathlib import Path
import sys,os,json
ROOT=Path(__file__).resolve().parent.parent
sys.path.insert(0,str(ROOT/'tools'))
from extract_ics import parse_ics,frame_image
from PIL import Image,ImageFilter
import numpy as np
SRC=ROOT/'analysis/original-resources'; OUT=ROOT/'assets'; OUT.mkdir(exist_ok=True)
if not SRC.exists():
    # Reproducible extraction from the user-supplied original bundle (read-only input).
    import subprocess
    SRC.mkdir(parents=True,exist_ok=True)
    subprocess.run(['unzip','-q',str(ROOT/'Fortress2 Blue Arcade.app/Contents/Resources/Resource.zip'),'-d',str(SRC)],check=True)
(ROOT/'analysis/catalog').mkdir(parents=True,exist_ok=True) if False else None

CACHE={}
def raw_rgba(name,fi=0):
    key=(name,fi)
    if key in CACHE:return CACHE[key].copy()
    fs=parse_ics((SRC/name).read_bytes()); fr=fs[fi%len(fs)]
    im=frame_image(fr,'bgr').convert('RGBA')
    if fr['keyflag']:
        keyv=fr['key']; kc=((keyv>>16)&255,(keyv>>8)&255,keyv&255)
        a=np.array(im); m=(a[:,:,0]==kc[0])&(a[:,:,1]==kc[1])&(a[:,:,2]==kc[2]); a[m,3]=0; im=Image.fromarray(a)
    CACHE[key]=im.copy(); return im
def rgb555_array(rgb):
    a=rgb.astype(np.uint16); return ((a[:,:,0]>>3)|((a[:,:,1]>>3)<<5)|((a[:,:,2]>>3)<<10)).astype('<u2')
def save_img(name,rgb): (OUT/name).write_bytes(rgb555_array(rgb).tobytes())
def save_rgba(name,rgba):
    if rgba.ndim==2: rgba=rgba.reshape(-1,1,4)
    a=rgba.astype(np.uint16); out=((a[:,:,0]>>3)|((a[:,:,1]>>3)<<5)|((a[:,:,2]>>3)<<10)).astype('<u2'); out[rgba[:,:,3]<128]=0xFFFF; (OUT/name).write_bytes(out.astype('<u2').tobytes())
def resize_rgba(im,size):
    a=np.array(im.convert('RGBA')).astype(np.float32); al=a[:,:,3:4]/255.0; pre=a[:,:,:3]*al
    def rs(arr,mode): return np.array(Image.fromarray(arr.astype(np.float32),mode).resize(size,Image.Resampling.LANCZOS))
    r=rs(pre[:,:,0],'F');g=rs(pre[:,:,1],'F');b=rs(pre[:,:,2],'F');aa=rs(a[:,:,3],'F')
    rgb=np.stack([r,g,b],axis=2); den=np.maximum(aa[:,:,None],1e-3); rgb=np.clip(rgb/den*255.0/255.0,0,255) # premult was 0..255
    out=np.zeros((size[1],size[0],4),dtype=np.uint8); out[:,:,:3]=np.clip(np.stack([r,g,b],axis=2)*255.0/den,0,255); out[:,:,3]=np.clip(aa,0,255); return Image.fromarray(out,'RGBA')
# --- full-screen illustrations ---
SCREENS={'title':'FDB36700','select':'FDC210AC','challenger':'FDBB3AB8','gameover':'FDDB77F0','victory':'FDE075D8'}
for dst,src in SCREENS.items():
    im=raw_rgba(src).convert('RGB').resize((240,160),Image.Resampling.LANCZOS); save_img(dst+'.bin',np.array(im)); print('screen',dst,src)
# --- HUD skin FDAB6DD8 (320x56 -> 240x42) ---
hud=resize_rgba(raw_rgba('FDAB6DD8'),(240,42)); ha=np.array(hud); hmask=ha[:,:,3]<128; ha[hmask]=[8,14,30,255]; save_img('hud.bin',ha[:,:,:3]); (OUT/'hud.bin').write_bytes(rgb555_array(ha[:,:,:3]).tobytes())
# preview actual RGBA on dark
prev=Image.new('RGB',hud.size,(25,28,38)); prev.paste(hud,(0,0),hud); prev.resize((720,126),Image.Resampling.NEAREST).save(ROOT/'analysis/generated-hud-preview.png')
# --- stages ---
STAGES=[('Moonlit Ruins','FD525D98','FD0D8B38'),('Sunset Mesa','FD73C3B0','FD00B8E0'),('Star Bridge','FD68A1A8','FD0575D8'),('Crimson Peaks','FD30F780','FD00B8E0')]
WORLD_H=118; FG_H=64; FG_Y=WORLD_H-FG_H; surfaces=[]
for i,(nm,bgid,fgid) in enumerate(STAGES):
    bg=raw_rgba(bgid).convert('RGB').resize((240,WORLD_H),Image.Resampling.LANCZOS); bgarr=np.array(bg); save_img(f'stage{i}_bg.bin',bgarr)
    fg=raw_rgba(fgid); fh=round(fg.height*240/fg.width); rs=resize_rgba(fg,(240,fh)); ar=np.array(rs)
    canvas=np.zeros((FG_H,240,4),dtype=np.uint8); off=FG_H-fh; canvas[off:off+fh]=ar
    save_rgba(f'stage{i}_fg.bin',canvas)
    frame=bgarr.copy(); fgmask=canvas[:,:,3]>=96; region=frame[FG_Y:FG_Y+FG_H]; region[fgmask]=canvas[:,:,:3][fgmask]; save_img(f'stage{i}_frame.bin',frame)
    opaque=canvas[:,:,3]>=96; surf=[]
    for x in range(240):
        ys=np.where(opaque[:,x])[0]; surf.append(int(ys[0]) if len(ys) else -1)
    # repair transparent gaps with linear interpolation of neighbouring columns
    known=[x for x in range(240) if surf[x]>=0]; repaired=[]
    for x in range(240):
        if surf[x]>=0: repaired.append(surf[x]);continue
        prev=max((k for k in known if k<x),default=None); nxt=min((k for k in known if k>x),default=None)
        if prev is None and nxt is None: v=40
        elif prev is None: v=surf[nxt]
        elif nxt is None: v=surf[prev]
        else: v=round(surf[prev]+(surf[nxt]-surf[prev])*(x-prev)/(nxt-prev))
        repaired.append(int(v))
    # world y of surface
    worlds=[FG_Y+y for y in repaired]; surfaces.append(worlds)
    print('stage',i,nm,bgid,fgid,'fg h',fh,'surface world',min(worlds),max(worlds),'at',[(x,worlds[x]) for x in [0,20,40,60,80,100,120,140,160,180,200,220,239]])
# render stage preview composites with baseline boxes for spawn visibility
for i,s in enumerate(surfaces):
    bg=np.array(Image.open(OUT/f'stage{i}_bg.bin').name if False else Image.new('RGB',(1,1))) if False else None
# --- roster icons from corrected original select template ---
temp=raw_rgba('FDC210AC'); tw,th=temp.size
icons=[]
for idx in range(12):
    c=idx%6; row=idx//6; ox=9+45*c; oy=43 if row==0 else 86
    cell=np.array(temp.crop((ox,oy,ox+38,oy+35))).copy(); H,W=cell.shape[:2]
    def bgpix(r,g,b): return r>215 and g>145 and b<230 and int(r)>int(g)+4 and int(g)>int(b)+18
    vis=np.zeros((H,W),bool); st=[]
    for x in range(W):
        for y in (0,H-1):
            r,g,b=cell[y,x,:3]
            if bgpix(r,g,b) and not vis[y,x]:vis[y,x]=True;st.append((y,x))
    for y in range(H):
        for x in (0,W-1):
            r,g,b=cell[y,x,:3]
            if bgpix(r,g,b) and not vis[y,x]:vis[y,x]=True;st.append((y,x))
    while st:
        y,x=st.pop()
        for dy,dx in ((1,0),(-1,0),(0,1),(0,-1)):
            yy,xx=y+dy,x+dx
            if 0<=yy<H and 0<=xx<W and not vis[yy,xx]:
                r,g,b=cell[yy,xx,:3]
                if bgpix(r,g,b):vis[yy,xx]=True;st.append((yy,xx))
    # drop tiny disconnected palette speckles left along the golden cell edges
    seen=np.zeros((H,W),bool)
    for yy in range(H):
        for xx in range(W):
            if vis[yy,xx] or seen[yy,xx]: continue
            comp=[]; stack=[(yy,xx)]; seen[yy,xx]=True
            while stack:
                cy,cx=stack.pop(); comp.append((cy,cx))
                for dy,dx in ((1,0),(-1,0),(0,1),(0,-1)):
                    ny,nx=cy+dy,cx+dx
                    if 0<=ny<H and 0<=nx<W and not seen[ny,nx] and not vis[ny,nx]: seen[ny,nx]=True; stack.append((ny,nx))
            if len(comp)<4:
                for cy,cx in comp: vis[cy,cx]=True
    cell[vis]=[0,0,0,0]; icons.append(cell)
allicons=np.concatenate([a.reshape(-1,4) for a in icons],axis=0); save_rgba('icons.bin',allicons)
# preview atlas on dark checker
prev=Image.new('RGB',(12*40,39),(25,30,42));
for i,a in enumerate(icons):
    im=Image.fromarray(a,'RGBA');prev.paste(im,(2+i*40,2),im)
prev.resize((12*40*2,39*2),Image.Resampling.NEAREST).save(ROOT/'analysis/generated-icons-preview.png')
# --- rocket FDE648E4: original ANIM FRAM rects have different sizes, use its clean first flight frame ---
rock=[np.array(raw_rgba('FDE648E4',0))]; save_rgba('rocket.bin',rock[0]); print('rocket packed',rock[0].shape)
# --- original explosion FE49711C: 18 FRAM rects, each tightly bounded with its own w/h ---
ex=[]; bw=[]; bh=[]
for fi in range(18):
    a=np.array(raw_rgba('FE49711C',fi)); ex.append(a); bh.append(a.shape[0]); bw.append(a.shape[1])
offs=[]; off=0
for a in ex: offs.append(off); off+=a.shape[0]*a.shape[1]
save_rgba('explosion.bin',np.concatenate([a.reshape(-1,4) for a in ex],axis=0)); print('explosion packed',len(ex),list(zip(bw,bh)))
with open(ROOT/'src/fx_meta.h','w') as f:
    f.write('/* Generated by tools/build_assets.py: original tightly-cropped FE49711C animation frames. */\n#ifndef FX_META_H\n#define FX_META_H\n')
    def arr(name,typ,vals): f.write(f'static const {typ} {name}[{len(vals)}] = {{ '+','.join(str(v) for v in vals)+' };\n')
    arr('fx_w','u16',bw); arr('fx_h','u16',bh); arr('fx_off','u32',offs); f.write('#endif\n')
# preview sprite atlas using original per-frame rectangles
pr=Image.new('RGB',(18*160,270),(20,24,33))
for i,a in enumerate(ex):
    im=Image.fromarray(a,'RGBA'); pr.paste(im,(i*160+(160-a.shape[1])//2,0),im)
im=Image.fromarray(rock[0],'RGBA'); pr.paste(im,(20,210),im); pr.resize((18*160,270),Image.Resampling.NEAREST).save(ROOT/'analysis/generated-fx-preview.png')
# --- metadata header ---
with open(ROOT/'src/stage_meta.h','w') as f:
    f.write('/* Generated by tools/build_assets.py from original RIFF/ICS terrain alphas. */\n#ifndef STAGE_META_H\n#define STAGE_META_H\n#define NUM_STAGES 4\n#define WORLD_H 118\n#define FG_H 64\n#define FG_Y 54\nstatic const unsigned char stage_surface[NUM_STAGES][240] = {\n')
    for s in surfaces: f.write('{ '+','.join(str(v) for v in s)+' },\n')
    f.write('};\nstatic const char *const stage_names[NUM_STAGES] = { "MOONLIT RUINS", "SUNSET MESA", "STAR BRIDGE", "CRIMSON PEAKS" };\n#endif\n')
with open(ROOT/'assets/assets.manifest.json','w') as f: json.dump({'rgb555':'BGR555 little endian; 0xFFFF transparent in RGBA sprites','screens':SCREENS,'hud':'FDAB6DD8 downscaled 240x42','icons':{'template':'FDC210AC','count':12,'w':38,'h':35},'rocket':{'id':'FDE648E4','frames':1,'w':50,'h':19},'explosion':{'id':'FE49711C','frames':18,'tight_per_frame':True},'stages':STAGES},f,indent=2)
print('wrote',len(list(OUT.glob('*.bin'))),'blobs',sum(f.stat().st_size for f in OUT.glob('*.bin')),'bytes')
