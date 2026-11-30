#!/usr/bin/env python3
"""Targeted static audit, not a chip access tool.
Report diagnostic dependencies and possible bus arbitration, no OEM code,
certificate bytes, signing requests or runtime permission assertions.
"""
import hashlib,json,pathlib,re,sys
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def lines(p,tokens):
    out=[]
    for n,s in enumerate(p.read_text(errors='replace').splitlines(),1):
        hit=[t for t in tokens if t in s]
        if hit:out.append(dict(line=n,markers=hit,comment=s.lstrip().startswith(('#','//'))))
    return out
if sys.argv[1]=='--upstream':
    root=pathlib.Path(sys.argv[2])
    tokens=['mhi2q_i2c_lock','mhi2q_i2c_unlock','DCMD_I2C_LOCK','DCMD_I2C_UNLOCK','devctl(','devctlv(','I2C_LOCK','I2C_UNLOCK']
    rows=[]
    for p in (root/'wireless'/'daemon').rglob('*'):
        if not p.is_file() or p.is_symlink() or p.suffix not in ('.c','.h','.rs') or p.stat().st_size>1000000:continue
        if any(x in str(p.relative_to(root)).lower() for x in ('fixture','mock','probe','test','vendor/')):continue
        h=lines(p,tokens)
        if h:rows.append(dict(path=str(p.relative_to(root)),sha256=sha(p),references=h))
    assert rows
    print(json.dumps(dict(scope='upstream production source lock mechanism references only',records=rows,physical_verified=False,lease_verified=False),indent=2))
    sys.exit(0)
from elftools.elf.elffile import ELFFile
root=pathlib.Path(sys.argv[1])
pins={'auth_chip_diagnostic':'6bbb6ae932acd83d013af69595102188506ec5594084c38d072bac584617e367','libairplay.so':'193a4fd9101ec2aa05e7159cfa307b96500810d379ca74a194f172adc13a46b5','check_auth_chip.sh':'19322aa9f60e5da3677b869a5a39215943c4f9f9553bad445e0d44490c6a8f9c'}
def exact(name):
    hits=[p for p in root.rglob(name) if p.is_file() and not p.is_symlink() and sha(p)==pins[name]]
    assert hits, name
    return hits[0]
out={}
for name in ('auth_chip_diagnostic','libairplay.so'):
    p=exact(name)
    with p.open('rb') as f:
        e=ELFFile(f);assert e.elfclass==32 and e['e_machine']=='EM_ARM'
        ds=e.get_section_by_name('.dynsym');assert ds is not None
        imports=sorted({s.name for s in ds.iter_symbols() if s['st_shndx']=='SHN_UNDEF' and s.name})
        # Audit all diagnostic imports, restrict library output to relevant system APIs.
        keep=re.compile(r'^(open|close|read|write|devctl|ioctl|fcntl|i2c|pthread_mutex|sem_|MsgSend|Connect|mmap|munmap|system|spawn|exec|unlink|remove|rename|fopen|fwrite|fsync|slog|exit)',re.I)
        dyn=e.get_section_by_name('.dynamic')
        out[name]={'sha256':pins[name],'imports':imports if name=='auth_chip_diagnostic' else [x for x in imports if keep.search(x)],'needed':[t.needed for t in dyn.iter_tags('DT_NEEDED')] if dyn else []}
p=exact('check_auth_chip.sh')
out['factory_script']={'sha256':pins[p.name],'references':lines(p,['auth_chip_diagnostic','/dev/i2c8','exit','return','if ','else','fi','case ','esac','$?','test ','echo','sleep','rm ','touch ','mount ','kill ','reboot','slog'])}
print(json.dumps({'scope':'exact original diagnostic imports and wrapper return-control references; presence of imports does not prove read-only behavior or bus lease','records':out,'physical_verified':False,'safe_to_execute':False,'installable':False},indent=2))
