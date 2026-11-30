#!/usr/bin/env python3
"""Static, exact original firmware only. No original binaries/log contents exported.
Identify original driver and startup references, not runtime chip availability.
"""
import concurrent.futures, hashlib, json, pathlib, re, sys
root=pathlib.Path(sys.argv[1]).resolve()
TOKENS=(b'/dev/i2c8',b'i2c-tegra2',b'i2cioc',b'check_auth_chip',b'auth_chip_diagnostic',b'APSMFiPlatform_Initialize',b'APSMFiPlatform_CopyCertificate',b'APSMFiPlatform_CreateSignature',b'usblauncher_otg',b'libairplay.so')
PIN='193a4fd9101ec2aa05e7159cfa307b96500810d379ca74a194f172adc13a46b5'
NAMES={'check_auth_chip.sh','auth_chip_diagnostic','usblauncher_otg.lua','iap2.cfg','libairplay.so','i2c-tegra2','i2cioc','mm-ipod','ipod-drvr-iap2.so'}
def scan(area):
    base=root/area
    if not base.is_dir():raise RuntimeError(f'missing area {area}')
    rows=[]; count=0; errors=0
    for p in base.rglob('*'):
        try:
            if p.is_symlink() or not p.is_file() or not p.resolve().is_relative_to(base):continue
            size=p.stat().st_size
            if not 0<size<=32*1024*1024:continue
            count+=1
            named=p.name in NAMES
            b=p.read_bytes()
            elf=b.startswith(b'\x7fELF')
            # Only expose fixed token names and line/byte locations, no arbitrary OEM text.
            if elf and not named:continue
            if not elf and not named and (b'\0' in b[:4096] or size>1024*1024):continue
            hits={}
            for token in TOKENS:
                at=b.find(token)
                if at>=0:
                    hits[token.decode()]={'first_offset':at,'count':b.count(token)}
                    if not elf:hits[token.decode()]['line']=b[:at].count(b'\n')+1
            if not named and not hits:continue
            h=hashlib.sha256(b).hexdigest()
            rows.append({'path':str(p.relative_to(root)),'sha256':h,'kind':'ELF' if elf else 'config_or_script','references':hits,'matches_prior_airplay':h==PIN})
        except OSError:errors+=1
    return {'area':area,'scanned':count,'read_errors':errors,'matches':sorted(rows,key=lambda x:x['path'])}
with concurrent.futures.ThreadPoolExecutor(max_workers=3) as pool:
    result=list(pool.map(scan,['app70','stage1','stage2']))
hits=[m for a in result for m in a['matches']]
print(json.dumps({'scope':'exact archived K1006-2 MU1005 original firmware; static startup and MFi references only','areas':result,'pinned_airplay_present':any(m['matches_prior_airplay'] for m in hits),'device_path_references':sum('/dev/i2c8' in m['references'] for m in hits),'driver_references':sum('i2c-tegra2' in m['references'] or 'i2cioc' in m['references'] for m in hits),'runtime_verified':False,'installable':False},indent=2))
if not all(a['scanned'] for a in result):raise SystemExit('incomplete original extraction')
