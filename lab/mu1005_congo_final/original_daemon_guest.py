#!/usr/bin/env python3
"""Reuse known QNX network guest preparation; substitute only original files."""
from pathlib import Path
import sys,re
p=Path(sys.argv[1]);stage=Path(sys.argv[2]);name=sys.argv[3]
s=p.read_text()
assert name in ("wcpd","wcppaird")
def one(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
# Existing preparer already adds real QNX network manager and SDK libraries.
s=s.replace("mu1005-donor-lab",name)
one('cp "${QNX_DONOR_DIO_FIXTURE:?missing lab configuration}" "$WORK/dio_manager.json"','\n'.join('cp "${QNX_CONGO_STAGE:?}/'+f.name+'" "$WORK/'+f.name+'"' for f in sorted(stage.iterdir()) if f.name!=name))
one("[perms=0444] dio_manager.json","\n".join("[+raw +page_align perms=0555] "+f.name for f in sorted(stage.iterdir()) if f.name!=name))
# No external QEMU networking; actual guest loopback only.
# Keep real network-manager setup, but replace fixed-delay U-Boot input.
# Save the exact serial log even when the new boot driver fails.
a=s.index("( printf '\\n'; sleep 4")
b=s.index("\nif ! grep -q '@@QNXRUN-START@@'",a)
s=s[:a]+'''python3 "${QNX_CONGO_BOOT_DRIVER:?missing serial driver}" "$Q/u-boot.bin" "$WORK/fat" "$LOG" || true
[ -z "${QEMU_KEEP_LOG:-}" ] || cp "$LOG" "$QEMU_KEEP_LOG"
'''+s[b:]
# procfs IFS directories are read-only: use QNX writable shared memory
# for guest-only logs, and a fixed harmless debug flag in the IFS.
one('cp "$BIN" "$WORK/$NAME"', 'cp "$BIN" "$WORK/$NAME"\nprintf "debug\\n" > "$WORK/debug-marker"')
one("[type=dir] /tmp", "\n".join([
    "[type=link] /tmp=/dev/shmem",
    "[type=dir] /mnt",
    "[type=dir] /mnt/ota",
    "[type=dir] /mnt/ota/app",
    "[perms=0444] /mnt/ota/app/debug_wificp=debug-marker",
]))
# Preserve manifest if mkifs fails; identify the exact failing line next time.
one('echo "mkifs failed:" >&2; tail -6 "$WORK/mkifs.log" >&2; exit 1;', 'echo "mkifs failed:" >&2; tail -6 "$WORK/mkifs.log" >&2; nl -ba "$WORK/test.build" >&2; exit 1;')
# Traverse real DT_NEEDED of every staged donor library, not just daemon.
# Never replace an upstream/stock library with a fake implementation.
libs=[f.name for f in sorted(stage.iterdir()) if f.name!=name]
one('pending="io-pkt-v4-hc ifconfig slogger random '+name+'"',
    'pending="io-pkt-v4-hc ifconfig slogger random '+name+' '+' '.join(libs)+'"')
one('seen=" libc.so.3 libm.so.2 libsocket.so.3 "',
    'seen=" libc.so.3 libm.so.2 libsocket.so.3 '+' '.join(libs)+' "')
# A real missing target SDK dependency is evidence, not permission to stub it.
one('cp "$T/lib/$lib" "/w/$lib" 2>/dev/null || cp "$T/usr/lib/$lib" "/w/$lib" || exit 1',
    'cp "$T/lib/$lib" "/w/$lib" 2>/dev/null || cp "$T/usr/lib/$lib" "/w/$lib" || { echo "DONOR_DEPENDENCY_UNAVAILABLE $exe $lib" >&2; exit 1; }')
# Stage SDK providers detected from program headers even for sectionless ELF.
sdk=stage.with_name(stage.name+"-sdk.txt").read_text().split()
for n in sdk:assert re.fullmatch(r"[A-Za-z0-9_.+-]+",n)
sdk=[n for n in sdk if n not in ("libc.so.3","libm.so.2","libsocket.so.3")]
prefix='\n'.join('cp "$T/lib/'+n+'" "/w/'+n+'" 2>/dev/null || cp "$T/usr/lib/'+n+'" "/w/'+n+'" || exit 1\necho "[+raw +page_align perms=0555] '+n+'" >> /w/test.build' for n in sdk)
if sdk:
    a='pending="io-pkt-v4-hc ifconfig slogger random '+name+' '+' '.join(libs)+'"'
    one(a,prefix+'\n'+a[:-1]+' '+' '.join(sdk)+'"')
    a='seen=" libc.so.3 libm.so.2 libsocket.so.3 '+' '.join(libs)+' "'
    one(a,a[:-1]+' '.join(sdk)+' "')
# Only disposable guest libc, genuine original stack-protection implementation.
assert stage.with_name(stage.name+"-oem-libc").is_file()
one('cp "$BIN" "$WORK/$NAME"', 'cp "$BIN" "$WORK/$NAME"\ncp "$QNX_CONGO_STAGE-oem-libc" "$WORK/oem-libc.so.3"')
one('export MKIFS_PATH=/w:$T/boot/sys:$T/bin:$T/sbin:$T/lib:$T/usr/lib',
    'cp /w/oem-libc.so.3 /w/libc.so.3\nexport MKIFS_PATH=/w:$T/boot/sys:$T/bin:$T/sbin:$T/lib:$T/usr/lib')
one('libc.so.3\nlibm.so.2','[+raw +page_align perms=0555] libc.so.3\nlibm.so.2')
# R414 confirmed the exact target kernel executes the previously failing
# Thumb NEON after a sleep without any instruction workaround.
import hashlib
boot=Path(sys.argv[4])
kernel=boot/"procnto-smp-instr"
assert hashlib.sha256(kernel.read_bytes()).hexdigest()=="61b0eec5495af01b31597bb3a98938d70da5047a9783f91d02361582ed8cf3a5"
one('cp "$BIN" "$WORK/$NAME"', 'cp "$BIN" "$WORK/$NAME"\ncp "$QNX_OEM_BOOT/procnto-smp-instr" "$WORK/oem-procnto"')
one('cp /w/oem-libc.so.3 /w/libc.so.3','cp /w/oem-libc.so.3 /w/libc.so.3\ncp /w/oem-procnto /w/procnto-smp')
p.write_text(s)
