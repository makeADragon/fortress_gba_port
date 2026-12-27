#!/usr/bin/env python3
"""Regression for the missing-unit bug: after the battle is on screen, inspect many
consecutive real mGBA display frames. Every single presented frame must be identical,
complete, and contain both the player and rival in the battle screenshot."""
import subprocess,hashlib,json,sys
from pathlib import Path
from PIL import Image
ROOT=Path(__file__).resolve().parent.parent; TMP=ROOT/'build/test'; TMP.mkdir(parents=True,exist_ok=True)
nm={l.split()[2]:l.split()[0] for l in subprocess.check_output(['arm-none-eabi-nm','-n',str(ROOT/'build/port.elf')],text=True).splitlines() if len(l.split())>=3}
p=subprocess.Popen([str(ROOT/'tools/bin/mgba_run'),str(ROOT/'dist/Fortress2BlueArcade.gba')],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,text=True,bufsize=1)
def cmd(s):p.stdin.write(s+'\n');p.stdin.flush()
def reg(n):cmd('reg '+nm[n]);return int(p.stdout.readline().split('=')[1],16)
def shot(i):
 fn=TMP/f'consecutive-{i:03d}.ppm';cmd('shot '+str(fn));p.stdout.readline();im=Image.open(fn).convert('RGB');return im,fn
cmd('run 60');cmd('keys A');cmd('run 24');cmd('keys NONE');cmd('run 40')
while reg('state')!=1:cmd('run 1')
cmd('keys A');cmd('run 24');cmd('keys NONE');cmd('run 20')
while reg('state')!=3:cmd('run 1')
# Wait until the first complete battle frame has actually been presented.
frames=[]
for i in range(20):
 im,fn=shot(i);frames.append((im,fn))
 r,g,b=im.getpixel((10,5))
 if (r,g,b)==(0,8,24) and len(im.getcolors(1000000))>2200:break
 cmd('run 1')
first=frames[-1][0];assert first.getpixel((10,5))==(0,8,24)
# 120 consecutive emulated display frames while the AIM screen is on display.
hashes=[];bad=[];complete_count=0
for i in range(120):
 im,fn=shot(i+100);data=im.tobytes();h=hashlib.sha256(data).hexdigest();hashes.append(h)
 r,g,b=im.getpixel((10,5))
 if (r,g,b)==(0,8,24) and im.tobytes()==first.tobytes():complete_count+=1
 else:bad.append((i,(r,g,b),len(im.getcolors(1000000))))
 cmd('run 1')
# Verify the golden frame actually contains colored spacecraft in both expected zones,
# not just background/HUD. Player is upper-left, rival upper-right.
def colorful(im,box):
 cr=im.crop(box);cols=cr.getcolors(1000000);return len(cols),sum(n for n,c in cols if c!=(0,8,24))
left=colorful(first,(24,37,64,75));right=colorful(first,(170,37,220,75));
print('golden sha256',hashlib.sha256(first.tobytes()).hexdigest(),'unique colors',len(first.getcolors(1000000)))
print('player zone colors/pixels',left,'rival zone colors/pixels',right)
print('consecutive frames',len(hashes),'exactly matching complete battle frames',complete_count,'partial/incorrect',len(bad),'distinct hashes',len(set(hashes)))
if bad:print('bad samples',bad[:8])
res={'frames_inspected':len(hashes),'complete_battle_frames':complete_count,'partial_or_mismatched_frames':len(bad),'distinct_frame_hashes':len(set(hashes)),'golden_frame_sha256':hashlib.sha256(first.tobytes()).hexdigest(),'player_zone_unique_colors':left[0],'rival_zone_unique_colors':right[0],'passed':complete_count==len(hashes) and left[0]>20 and right[0]>20}
(ROOT/'docs/render-report.json').write_text(json.dumps(res,indent=2));first.save(ROOT/'docs/screenshots/11-shadow-render-proof.png')
cmd('quit');p.wait(timeout=10)
assert res['passed'],res
