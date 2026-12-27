#!/usr/bin/env python3
"""Decode Fortress2 Blue Arcade's RIFF/ICS ANIH-FRAM images (24bpp RLE and raw)."""
import struct,sys,os,json
from pathlib import Path
from PIL import Image

def u32(b,o): return struct.unpack_from('<I',b,o)[0]
def parse_ics(data):
    if data[:4]!=b'RIFF' or data[8:12]!=b'ICS ': raise ValueError('not RIFF/ICS')
    pos=12; frames=[]; nframes=None
    while pos+8<=len(data):
        tag=data[pos:pos+4]; size=u32(data,pos+4); p=pos+8; end=p+size
        if tag==b'ANIH':
            nframes=u32(data,p)
        elif tag==b'FRAM':
            w,h,bpp,packed,keyed=struct.unpack_from('<IIHBB',data,p)
            key=u32(data,p+12)
            if bpp not in (8,16,24,32): raise ValueError(f'bpp {bpp}')
            bpp_bytes=(bpp+7)//8
            q=p+28; rows=[]; mode=packed; keyflag=keyed
            for y in range(h):
                if mode==0:
                    row=data[q:q+w*bpp_bytes]; q+=w*bpp_bytes
                    if len(row)!=w*bpp_bytes: raise ValueError('short raw row')
                elif mode==1:
                    row=bytearray()
                    while len(row)<w*bpp_bytes:
                        t=data[q]; q+=1
                        if t<128:
                            n=min(t+1,w-len(row)//bpp_bytes)
                            row+=data[q:q+n*bpp_bytes]; q+=n*bpp_bytes
                        else:
                            n=min(t-127,w-len(row)//bpp_bytes)
                            pat=data[q:q+bpp_bytes]; q+=bpp_bytes
                            row+=pat*n
                    if len(row)!=w*bpp_bytes: raise ValueError('row overrun')
                else: raise ValueError(f'compression {mode}')
                rows.append(bytes(row)); q=(q+3)&~3
            frames.append({'w':w,'h':h,'bpp':bpp,'mode':mode,'keyflag':keyflag,'key':key,'rows':rows,'end':q})
        pos=end+(end&1)
    return frames

def frame_image(frame, order='bgr'):
    w,h,b=frame['w'],frame['h'],frame['bpp']
    if b==24:
        raw=b''.join(frame['rows'])
        if order=='bgr':
            import numpy as np
            a=np.frombuffer(raw,dtype=np.uint8).reshape(h,w,3)[:,:,::-1].copy()
            raw=a.tobytes()
        return Image.frombytes('RGB',(w,h),raw)
    if b==32:
        return Image.frombytes('RGBA',(w,h),b''.join(frame['rows']),'raw','BGRA')
    raise ValueError('unsupported preview bpp '+str(b))

if __name__=='__main__':
    src=Path(sys.argv[1]); out=Path(sys.argv[2]); out.mkdir(parents=True,exist_ok=True)
    for name in sys.argv[3:]:
        f=src/name; fs=parse_ics(f.read_bytes())
        print(name,len(fs),[(x['w'],x['h'],x['bpp'],x['mode'],x['keyflag'],hex(x['key']),x['end']) for x in fs][:8])
        for i,fr in enumerate(fs):
            im=frame_image(fr,'bgr')
            if max(fr['w'],fr['h'])>640: im=im.copy(); im.thumbnail((640,480))
            im.save(out/f'{name}_{i}.png')
