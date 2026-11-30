#!/usr/bin/env python3
"""Exact named stage1 binaries only. Symbol/string evidence, never execute."""
import hashlib,json,pathlib,re,sys
from elftools.elf.elffile import ELFFile
root=pathlib.Path(sys.argv[1])
rows=[]
for p in root.rglob('*'):
    if p.name not in ('i2c-tegra2','i2cioc') and not p.name.startswith(('libi2c','dev-i2c')):continue
    if not p.is_file() or p.is_symlink():continue
    data=p.read_bytes()
    if not data.startswith(b'\x7fELF'):continue
    with p.open('rb') as f:
        e=ELFFile(f)
        assert e.elfclass==32 and e['e_machine']=='EM_ARM'
        dyn=e.get_section_by_name('.dynamic')
        needed=[t.needed for t in dyn.iter_tags('DT_NEEDED')] if dyn else []
        symbols={}
        for sn in ('.dynsym','.symtab'):
            sec=e.get_section_by_name(sn)
            if sec is None:continue
            for s in sec.iter_symbols():
                if not re.search(r'i2c|lock|mutex|devctl|resmgr|iofunc|dispatch',s.name,re.I):continue
                symbols[s.name]=dict(defined=s['st_shndx']!='SHN_UNDEF',type=s['st_info']['type'])
        markers={t.decode():data.count(t) for t in (b'DCMD_I2C_LOCK',b'DCMD_I2C_UNLOCK',b'i2c_lock',b'i2c_unlock',b'io_devctl',b'iofunc_devctl',b'pthread_mutex_lock',b'pthread_mutex_unlock') if t in data}
        rows.append(dict(path=str(p.relative_to(root)),sha256=hashlib.sha256(data).hexdigest(),needed=needed,symbols=symbols,markers=markers))
assert any(pathlib.Path(x['path']).name=='i2c-tegra2' for x in rows)
print(json.dumps(dict(scope='static named original driver symbols and dependencies only; not proof of devctl implementation, lease or physical arbitration',records=rows,physical_verified=False,installable=False),indent=2))
