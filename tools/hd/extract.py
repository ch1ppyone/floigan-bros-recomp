"""Read US disc texture records and pass native PVR bytes to dreamcomp."""
from pathlib import Path
import struct
import subprocess
import sys
import csv
import tempfile

root = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/'localization'))
from ru import chunks, unpack, u, fs

def records(path):
    for index, chunk in enumerate(chunks(path.read_bytes())):
        typ = chunk[:4]
        if typ not in (b'MVCT', b'VCT ', b'FONT'):
            continue
        data = unpack(chunk)
        if typ == b'MVCT':
            base = 4 + 24*u(data,0)
        elif typ == b'FONT':
            base = u(data,0) + 8
        else:
            base = (data.index(0)+4) & ~3
        count = u(data,base)
        if typ == b'MVCT' and count != u(data,0):
            raise ValueError(path)
        offsets = [base+u(data,base+4+i*4) for i in range(count)]+[len(data)]
        for slot,(a,b) in enumerate(zip(offsets,offsets[1:])):
            yield (path.name,typ.decode().strip(),index,slot),data[a:b]

def native(record):
    kind,w,h = struct.unpack_from('<III',record)
    if kind == 3:
        pixels = record[12:12+4*w*h]
        opaque = min(pixels[3::4]) == 255
        return w,h,1 if opaque else 2,1,twiddle(pixels,w,h,opaque)
    if kind != 255:
        raise ValueError(kind)
    length,fmt,mode,tw,th = struct.unpack_from('<IBB2xHH',record,12)
    if (tw,th)!=(w,h) or mode not in (1,2,3,4) or fmt>3 or len(record)<16+length:
        raise ValueError((w,h,tw,th,fmt,mode,length))
    raw = record[24:16+length]
    if mode == 2:
        raw = bytes(4)+raw
    return w,h,fmt,mode,raw

def twiddle(data,w,h,opaque):
    out = bytearray(w*h*2)
    spread = [sum(((v>>i)&1)<<(2*i) for i in range(10)) for v in range(w)]
    for y in range(h):
        for x in range(w):
            b,g,r,a = data[4*(y*w+x):4*(y*w+x+1)]
            value = ((r>>3)<<11|(g>>2)<<5|(b>>3)) if opaque else ((a>>4)<<12|(r>>4)<<8|(g>>4)<<4|(b>>4))
            struct.pack_into('<H',out,2*(spread[y]+2*spread[x]),value)
    return out

def main():
    work = root/'workspace/hd/full'
    output = work/'source'
    output.mkdir(parents=True,exist_ok=True)
    lib=root/'workspace/builds/beta/dreamcomp/engine/render/libdream_render.a'
    subprocess.run(['c++','-O2','-std=c++20','-I'+str(root/'tools/dreamcomp/engine/render/include'),
                    Path(__file__).with_name('decode.cpp'),lib,'-o',work/'decode'],check=True)
    rows=[]
    archives=sorted(fs.glob('*.IFF'))
    with tempfile.TemporaryFile(dir=work) as stream:
        for path in archives:
            for info,record in records(path):
                w,h,fmt,mode,raw=native(record)
                rows.append((*info,w,h,fmt,mode))
                stream.write(f'{w} {h} {fmt} {mode} {len(raw)}\n'.encode()+raw)
        stream.seek(0)
        names=subprocess.check_output([work/'decode',output],stdin=stream,text=True).splitlines()
    if len(names)!=len(rows):
        raise ValueError('incomplete decode')
    with (work/'inventory.csv').open('w',newline='') as out:
        writer=csv.writer(out)
        writer.writerow(['archive','type','chunk','slot','width','height','format','layout','png'])
        for row,name in zip(rows,names):
            writer.writerow([*row,name])
    print(len(archives),'archives,',len(names),'records,',len(set(names)),'unique textures')

if __name__=='__main__':
    main()
