"""Stock IFS ELF carrier; no firmware changes or boot guarantee."""
import argparse,hashlib,pathlib,struct,json
PINS={41:"28cc4dc7cf0f4edbc7887911907d33d9bd90d6b64370b9d8e8c397e79a819042",51:"63c39f7d278e4684bd946d281e06a8f3eaa24fed28e0af2f30416561963c6006"}
def prepare(src,out,variant):
    d=pathlib.Path(src).read_bytes()
    sha=hashlib.sha256(d).hexdigest()
    if sha!=PINS[variant]:raise ValueError("stock digest mismatch")
    sig,version,flags1,flags2,hs,machine,entry,bias,image,ram,ram_size,start,stored,ip,isz=struct.unpack_from("<IHBBHH9I",d)
    assert sig==0xff7eeb and machine==42 and stored==len(d)
    assert entry==0x88013d80 and image==0x08010000 and bias==0x80000000
    vaddr=image+bias
    assert vaddr<=entry<vaddr+start<=vaddr+len(d)
    assert image+len(d)<=0x0c000000
    ident=b"\x7fELF"+bytes([1,1,1,0])+bytes(8)
    h=struct.pack("<16sHHIIIIIHHHHHH",ident,2,42,1,entry,52,0,0,52,32,1,0,0,0)
    ph=struct.pack("<8I",1,4096,vaddr,image,len(d),len(d),7,4096)
    carrier=(h+ph).ljust(4096,b"\0")+d
    assert hashlib.sha256(carrier[4096:]).hexdigest()==sha
    pathlib.Path(out).write_bytes(carrier)
    return dict(variant=variant,stock_sha256=sha,carrier_sha256=hashlib.sha256(carrier).hexdigest(),entry=hex(entry),physical_start=hex(image),physical_end_exclusive=hex(image+len(d)),declared_ram_size=ram_size,imagefs_size=isz,payload_unchanged=True,boot_verified=False)
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("variant",type=int,choices=PINS);p.add_argument("source");p.add_argument("out");a=p.parse_args();print(json.dumps(prepare(a.source,a.out,a.variant),indent=2))
