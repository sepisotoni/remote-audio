#!/usr/bin/env python3
"""Generate the repository's original rounded waveform mark as a multiresolution ICO.
No dependencies, external artwork, or fonts.
"""
import math, struct, pathlib, sys
out = pathlib.Path(sys.argv[1] if len(sys.argv)>1 else "build/remote-audio.ico")
out.parent.mkdir(parents=True,exist_ok=True)
def distance_segment(x,y,x1,y1,x2,y2):
    dx,dy=x2-x1,y2-y1
    t=max(0,min(1,((x-x1)*dx+(y-y1)*dy)/(dx*dx+dy*dy)))
    return math.hypot(x-(x1+t*dx),y-(y1+t*dy))
def pixel(x,y):
    # rounded gradient tile, white waveform + wireless arcs
    d=math.hypot(max(0,abs(x-128)-75),max(0,abs(y-128)-75))-47
    a=max(0,min(1,0.5-d))
    if not a:return (0,0,0,0)
    t=(x+y)/512
    rgb=tuple(round(a0+(b-a0)*t) for a0,b in zip((79,70,229),(13,148,136)))
    line=min(distance_segment(x,y,58,104,58,152),distance_segment(x,y,92,78,92,178),distance_segment(x,y,126,100,126,156))-9
    # arcs centered at left, only the right-hand section
    for rad in (42,76):
        if x>=138 and abs(y-128)<=rad*.78:
            line=min(line,abs(math.hypot(x-126,y-128)-rad)-8)
    white=max(0,min(1,0.5-line))
    rgb=tuple(round(c+(255-c)*white) for c in rgb)
    return (*rgb,round(255*a))
images=[]
for size in (16,24,32,48,64,128,256):
    raw=bytearray()
    for yy in range(size-1,-1,-1):
        for xx in range(size):
            # 4x supersample at small sizes
            vals=[pixel((xx+(a+.5)/2)*256/size,(yy+(b+.5)/2)*256/size) for a in range(2) for b in range(2)]
            r,g,b,a=(sum(v[i] for v in vals)//4 for i in range(4))
            raw.extend((b,g,r,a))
    mask=bytes(((size+31)//32)*4*size)
    dib=struct.pack("<IiiHHIIiiII",40,size,size*2,1,32,0,len(raw),0,0,0,0)+raw+mask
    images.append((size,dib))
header=struct.pack("<HHH",0,1,len(images))
offset=6+16*len(images)
entries=b""
for size,dib in images:
    dim=size%256
    entries+=struct.pack("<BBBBHHII",dim,dim,0,0,1,32,len(dib),offset)
    offset+=len(dib)
out.write_bytes(header+entries+b"".join(dib for _,dib in images))
