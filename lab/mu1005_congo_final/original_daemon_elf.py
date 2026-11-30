#!/usr/bin/env python3
"""Read real ELF32 ARM PT_DYNAMIC even when QNX IFS removed section headers."""
import struct
def needed(d):
    if len(d)<52 or d[:6]!=b"\x7fELF\x01\x01" or d[18:20]!=b"\x28\x00":
        raise ValueError("not ELF32 ARM")
    phoff=struct.unpack_from("<I",d,28)[0]
    entsize,count=struct.unpack_from("<HH",d,42)
    if entsize!=32 or count>256 or phoff+entsize*count>len(d):
        raise ValueError("invalid program headers")
    loads=[];dynamic=[]
    for i in range(count):
        typ,off,va,pa,sz,memsz,flags,align=struct.unpack_from("<8I",d,phoff+i*32)
        if typ in (1,2) and off+sz>len(d):raise ValueError("truncated segment")
        if typ==1:loads.append((off,va,sz))
        if typ==2:dynamic.append((off,sz))
    if not dynamic:return []
    if len(dynamic)!=1:raise ValueError("ambiguous PT_DYNAMIC")
    off,sz=dynamic[0]
    tags={};deps=[];ended=False
    for i in range(off,off+sz-7,8):
        tag,val=struct.unpack_from("<II",d,i)
        if tag==0:ended=True;break
        if tag==1:deps.append(val)
        if tag in (5,10):
            if tag in tags and tags[tag]!=val:raise ValueError("conflicting dynamic tags")
            tags[tag]=val
    if not ended:raise ValueError("unterminated PT_DYNAMIC")
    if not deps:return []
    va,sz=tags[5],tags[10]
    offsets={off+va-base for off,base,n in loads if base<=va and va+sz<=base+n}
    if len(offsets)!=1:raise ValueError("DT_STRTAB not uniquely mapped")
    off=offsets.pop();st=d[off:off+sz]
    result=[]
    for n in deps:
        if n>=len(st):raise ValueError("DT_NEEDED out of bounds")
        end=st.find(b"\0",n)
        if end<=n:raise ValueError("bad DT_NEEDED name")
        result.append(st[n:end].decode("ascii"))
    return result
