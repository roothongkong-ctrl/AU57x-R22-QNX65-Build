#!/usr/bin/env bash
# Actual SDK QNX shell/manifest review, fixture bytes only; never touches OEM or vehicle.
set -Eeuo pipefail
ROOT="$(pwd)"
UP=/tmp/qnx65-toolchain
OUT="$ROOT/media_r29_result"
mkdir -p "$OUT/fixture"
docker tag au57x-qnx65-cc:8.5 qnx65-armv7-toolchain:8.5
# Use POSIX cksum, not reflected CRC32; matches R24 J9 and R28 manifest.
cp media_skin_r29/music_cksum.c "$OUT/music_crc.c"
docker run --rm --platform linux/amd64 -v "$ROOT":/src -w /src au57x-qnx65-cc:8.5 sh -c '
T=/opt/qnx650/target/qnx6/armle-v7
echo "SDK J9/HMI inventory (absence means no OEM render test)"
find "$T" \( -name j9 -o -name libhybrid.so -o -name lsd.jxe \) -print
arm-unknown-nto-qnx6.5.0eabi-gcc -std=c99 -O2 -Wall -Wextra -Werror -march=armv7-a -mfpu=vfpv3-d16 -mfloat-abi=softfp -o media_r29_result/music_crc media_r29_result/music_crc.c
' | tee "$OUT/sdk_inventory.txt"
cp media_skin_r29/verify_payload.sh "$OUT/fixture/"
cat > "$OUT/fixture/music_r25_test.sh" <<'SH'
#!/bin/sh
set -eu
PATH=/proc/boot:/bin:/usr/bin
export PATH
ms27_size() { wc -c < "$1" | awk '{print $1}'; }
ms27_hash() { /proc/boot/music_crc "$1"; }
. /proc/boot/verify_payload.sh
[ "$(ms27_hash /proc/boot/music_good/payload/MusicSkinR21.jar)" = 930766865 ]
ms29_verify_payload /proc/boot/music_good
if ms29_verify_payload /proc/boot/music_bad; then exit 21; fi
echo MUSICSKIN_QNX_R29_PREFLIGHT_OK
SH
python3 - "$OUT/fixture" <<'PY'
from pathlib import Path
import sys,subprocess
p=Path(sys.argv[1])
files={'MusicSkinR21.jar':b'123456789','28999.png':b'\0fake first picture','28998.png':b'\xfffake second picture'}
rows=['MUSICSKIN_ROTATION_V1 2 30']
for name,b in files.items():
    (p/name).write_bytes(b)
    rows.append(f'{name} {len(b)} {int(subprocess.check_output(['cksum'],input=b).split()[0])}')
(p/'good.manifest').write_text('\n'.join(rows)+'\n')
rows[-1]='28998.png '+str(len(files['28998.png']))+' 0'
(p/'bad.manifest').write_text('\n'.join(rows)+'\n')
PY
python3 - "$UP/tests/qemu-run.sh" "$UP/tests/qemu-run-r29.sh" <<'PY'
from pathlib import Path
import sys
s=Path(sys.argv[1]).read_text()
a='cp "$BIN" "$WORK/$NAME"\n'
assert s.count(a)==1
s=s.replace(a,a+'cp "$MUSIC_FIXTURES/"* "$WORK/"\n',1)
a='\n$NAME\nEOF\n'
assert s.count(a)==1
extra='''sh
awk
wc
verify_payload.sh
music_r25_test.sh
[type=dir] music_good
[type=dir] music_good/payload
[type=dir] music_bad
[type=dir] music_bad/payload
[type=file] music_good/rotation.manifest=/w/good.manifest
music_bad/rotation.manifest=/w/bad.manifest
'''
for folder in ('music_good','music_bad'):
    for name in ('MusicSkinR21.jar','28999.png','28998.png'):
        extra+=f'{folder}/payload/{name}=/w/{name}\n'
extra+='[type=link] /bin/sh=/proc/boot/sh\n'
s=s.replace(a,'\n$NAME\n'+extra+'EOF\n',1)
Path(sys.argv[2]).write_text(s)
PY
chmod +x "$UP/tests/qemu-run-r29.sh"
MUSIC_FIXTURES="$OUT/fixture" QEMU_RUN_SECS=25 QEMU_TIMEOUT=90 QEMU_KEEP_LOG="$OUT/qnx_boot.log" "$UP/tests/qemu-run-r29.sh" "$OUT/music_crc" 8.5 | tee "$OUT/console.txt"
grep -Fq 'MUSICSKIN_BATCH_PREFLIGHT_OK count=2 seconds=30' "$OUT/console.txt"
grep -Fq MUSICSKIN_QNX_R29_PREFLIGHT_OK "$OUT/console.txt"
grep -Fq MUSICSKIN_QNX_TEST_OK "$OUT/console.txt"
