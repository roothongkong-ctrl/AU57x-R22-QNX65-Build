#!/usr/bin/env python3
"""Read-only targeted compatibility evidence; never execute firmware or donor code."""
import hashlib,json,pathlib,re,subprocess,sys,tarfile
mode,root=sys.argv[1],pathlib.Path(sys.argv[2])
def digest(b):return hashlib.sha256(b).hexdigest()
def matches(b,tokens):
    lines=b.decode('utf-8','replace').splitlines()
    out=[]
    for i,line in enumerate(lines,1):
        hits=[t for t in tokens if t in line]
        if hits:
            # Fixed tokens and numeric flags only. No full factory text or credentials.
            flags=re.findall(r'(?<![\w])(?:0x[0-9A-Fa-f]+|-[a-zA-Z]|[0-9]{1,6})(?![\w])',line)[:20]
            out.append({'line':i,'references':hits,'numeric_and_short_flags':flags,'comment':line.lstrip().startswith('#')})
    return out
if mode=='factory':
    names={'startup.sh','display-starter.sh','ooc-starter.sh','usblauncher.lua','usblauncher_otg.lua','medialauncher.json','iap2.cfg'}
    tokens=['i2c-tegra2','i2cioc','/dev/i2c8','usblauncher_otg','check_auth_chip','mm-ipod','auth_chip','authChip']
    rows=[]
    for area in ['stage1','stage2']:
        for p in (root/area).rglob('*'):
            if p.name not in names or p.is_symlink() or not p.is_file():continue
            b=p.read_bytes()
            h=matches(b,tokens)
            if h:rows.append({'path':str(p.relative_to(root)),'sha256':digest(b),'references':h})
    assert any('i2c-tegra2' in h['references'] for x in rows for h in x['references'])
    assert any('/dev/i2c8' in h['references'] for x in rows for h in x['references'])
elif mode=='congo':
    p=root/'MHI2QC_3638'/'wcp.tar.gz'
    tokens=['/dev/i2c8','wcppaird','wcpd','WCP_START','WCP_NVAIRPLAY','WCP_PAIRDIR','WCP_GATE','libairplay.so','dio_manager','pidin','sleep','USB']
    rows=[]
    with tarfile.open(p,'r:gz') as tar:
        for m in tar:
            if not m.isfile() or not m.name.endswith('.sh') or not 0<m.size<250000:continue
            b=tar.extractfile(m).read()
            h=matches(b,tokens)
            if h:rows.append({'path':m.name,'sha256':digest(b),'references':h})
    assert any('wcp-boot.sh' in x['path'] for x in rows)
elif mode=='luka':
    # Find actual references in source/build definitions, excluding all test and fixture contents.
    tokens=['mfi_stock.c','APSMFiPlatform_CopyCertificate','APSMFiPlatform_CreateSignature','MFiPlatform_CopyCertificate','MFiPlatform_CreateSignature']
    rows=[]
    for path in subprocess.check_output(['git','-C',str(root),'ls-files'],text=True).splitlines():
        if not path.startswith(('hook/','scripts/','wireless/')) or any(x in path.lower() for x in ('test','fixture','probe','vendor/')):continue
        p=root/path
        if not p.is_file() or p.is_symlink() or p.stat().st_size>1000000:continue
        if p.suffix not in ('.c','.h','.sh','.rs','.py','.md','.toml','.txt') and p.name not in ('Makefile','CMakeLists.txt'):continue
        b=p.read_bytes()
        h=matches(b,tokens)
        if h:rows.append({'path':path,'sha256':digest(b),'references':h})
    assert any(x['path']=='hook/wireless/mfi_stock.c' for x in rows)
else:raise SystemExit('bad route')
print(json.dumps({'route':mode,'records':sorted(rows,key=lambda x:x['path']),'scope':'static compatibility evidence only; not owner binding or actual authentication','runtime_verified':False,'installable':False},indent=2))
