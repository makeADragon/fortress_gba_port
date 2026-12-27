#!/usr/bin/env python3
"""Checks all four selectable stage themes and the B-button special shot in mGBA."""
import subprocess,sys,os,json
from pathlib import Path
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parent.parent; SH=ROOT/'docs/screenshots'
nm={l.split()[2]:l.split()[0] for l in subprocess.check_output(['arm-none-eabi-nm','-n',str(ROOT/'build/port.elf')],text=True).splitlines() if len(l.split())>=3}
def new():
 return subprocess.Popen([str(ROOT/'tools/bin/mgba_run'),str(ROOT/'dist/Fortress2BlueArcade.gba')],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,text=True,bufsize=1)
def cmd(p,s):p.stdin.write(s+'\n');p.stdin.flush()
def reg(p,a):cmd(p,'reg %08x'%a);l=p.stdout.readline();return int(l.split('=')[1],16)
def tap(p,k,h=5,r=7):cmd(p,'keys '+k);cmd(p,'run %d'%h);cmd(p,'keys NONE');cmd(p,'run %d'%r)
def complete_shot(p,path):
 for _ in range(10):
  tmp=str(ROOT/'build/variant.ppm');cmd(p,'shot '+tmp);p.stdout.readline();im=Image.open(tmp).convert('RGB')
  if im.getpixel((10,5))==(0,8,24): im.save(path);return im
  cmd(p,'run 1')
 raise RuntimeError('no complete frame')
res={'stages':[]}
def wait_state(p,want,limit=1200):
 for _ in range(limit):
  if reg(p,int(nm['state'],16))==want:return True
  cmd(p,'run 1')
 return False
for st in range(4):
 p=new();cmd(p,'run 50');
 for _ in range(20):
  cmd(p,'keys A');cmd(p,'run 12');cmd(p,'keys NONE');cmd(p,'run 8')
  if wait_state(p,1,20):break
 assert reg(p,int(nm['state'],16))==1
 for _ in range(st): tap(p,'R')
 val=reg(p,int(nm['stage_pref'],16)); assert val==st,(st,val)
 cmd(p,'keys A');cmd(p,'run 16');cmd(p,'keys NONE');cmd(p,'run 5')
 assert wait_state(p,3), 'battle never reached'
 path=SH/('map-%d.png'%st); im=complete_shot(p,str(path)); print('stage',st,'theme index',val,'docs/screenshots/'+path.name)
 res['stages'].append({'index':st,'name':['Moonlit Ruins','Sunset Mesa','Star Bridge','Crimson Peaks'][st],'stage_pref_readback':val,'frame_pixel':list(im.getpixel((10,5))),'unique_colors':len(im.getcolors(1000000))})
 if st==0:
  me=int(nm['me'],16);assert reg(p,me+36)==2
  cmd(p,'keys B');cmd(p,'run 6');cmd(p,'keys NONE');cmd(p,'run 2')
  phase=reg(p,int(nm['phase'],16));ammo=reg(p,me+36);print('special B -> phase',phase,'ammo',ammo);assert phase==2 and ammo==1
  # capture a complete frame while the special rocket is airborne
  for _ in range(80):
   shot=str(SH/'10-special-shot.png')
   cmd(p,'shot '+str(ROOT/'build/variant.ppm'));p.stdout.readline();im=Image.open(ROOT/'build/variant.ppm').convert('RGB')
   if im.getpixel((10,5))==(0,8,24) and reg(p,int(nm['phase'],16))==2:
    im.save(shot);break
   cmd(p,'run 1')
  res['special_b']={'phase':phase,'ammo_before':2,'ammo_after':ammo,'launched':True}
 cmd(p,'quit');p.wait(timeout=10)
# montage of all four original-art themes
W=480;H=320;sheet=Image.new('RGB',(2*W,2*(H+24)),(10,14,26));d=ImageDraw.Draw(sheet)
for i,s in enumerate(res['stages']):
 im=Image.open(SH/('map-%d.png'%i)).convert('RGB').resize((W,H),Image.Resampling.NEAREST);x=i%2*W;y=i//2*(H+24);sheet.paste(im,(x,y));d.text((x+8,y+H+5),f'{i+1}. {s["name"].upper()}',fill=(255,225,105))
sheet.save(SH/'maps.png');(ROOT/'docs/variant-report.json').write_text(json.dumps(res,indent=2));print(json.dumps(res,indent=2))
