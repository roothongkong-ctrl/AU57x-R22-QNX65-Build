#!/usr/bin/env python3
"""Host-only QNX 6.3.2 command/fault model; never touches real vehicle paths."""
import os, pathlib, subprocess, tempfile, sys
CASES = ["baseline","cp-p-fails","cp-fails","mv-f-fails","mv-fails","cat-fails","cksum-fails","cksum-corrupt","rm-fails","rmdir-fails","ls-ln-fails","mount-list-fails","df-header","df-wrong-root","df-invalid-free","df-low-space","flush-ok","flush-enosys","flush-eio","flush-eintr"]
PROBE = r'''#!/bin/sh
SD=$1
D=$2
ROOT=$3
T="$D/command-test"
mkdir "$T" || exit 1
FAIL=0
echo 'BEGIN capability probe (host fixture)'
for OPT in -ld -l -ln; do
 ls "$OPT" "$ROOT" || { echo "FAIL_ls_$OPT"; FAIL=1; }
done
for P in "$SD" "$ROOT"; do
 OUT=$(df -k "$P")
 RC=$?
 set -- $OUT
 if [ "$RC" = 0 ] && [ "$6" = "$P" ]; then
  case "$1:$4" in /dev/*:*) case "$4" in ''|*[!0-9]*) echo FAIL_df_format; FAIL=1;; *) if [ "$4" -lt 16384 ]; then echo FAIL_df_low; FAIL=1; fi;; esac;; *) echo FAIL_df_device; FAIL=1;; esac
 else echo FAIL_df_mount; FAIL=1; fi
done
mount || { echo FAIL_mount; FAIL=1; }
echo CCNN_PROBE > "$T/a" || exit 1
echo CCNN_PROBE > "$T/mvsrc" || exit 1
echo OLD > "$T/mvdst" || exit 1
echo CCNN_PROBE > "$T/mvplain" || exit 1
echo DELETE > "$T/remove" || exit 1
A=$(cksum < "$T/a")
RC=$?
if [ "$RC" != 0 ] || [ -z "$A" ]; then echo FAIL_cksum; FAIL=1; fi
cp "$T/a" "$T/b" || { echo FAIL_cp; FAIL=1; }
cp -p "$T/a" "$T/c" || { echo FAIL_cp_p; FAIL=1; }
cat "$T/a" > "$T/d" || { echo FAIL_cat; FAIL=1; }
mv "$T/mvplain" "$T/mvnew" || { echo FAIL_mv; FAIL=1; }
mv -f "$T/mvsrc" "$T/mvdst" || { echo FAIL_mv_f; FAIL=1; }
for P in b c d mvnew mvdst; do
 if [ -f "$T/$P" ] && [ ! -L "$T/$P" ] && [ -n "$A" ]; then
  B=$(cksum < "$T/$P"); RC=$?
  if [ "$RC" != 0 ] || [ "$A" != "$B" ]; then echo "FAIL_verify_$P"; FAIL=1; fi
 else echo "FAIL_verify_$P"; FAIL=1; fi
done
rm "$T/remove" && [ ! -e "$T/remove" ] || { echo FAIL_rm; FAIL=1; }
mkdir "$T/empty" && rmdir "$T/empty" && [ ! -e "$T/empty" ] || { echo FAIL_rmdir; FAIL=1; }
echo END_PROBE
exit "$FAIL"
'''
FLUSH = r'''#include <unistd.h>
#include <errno.h>
/* Tests the fsync retry/error semantics on an inherited descriptor.
 * Not the production R12.3 helper; does not open paths or modify bytes. */
int main(void) {
 int rc;
 do { rc=fsync(3); } while(rc<0 && errno==EINTR);
 return rc==0 ? 0 : 1;
}
'''
def write(p, s):
    p.write_text(s); p.chmod(0o755)
def run(case):
    with tempfile.TemporaryDirectory() as tmp:
        t=pathlib.Path(tmp)
        if case.startswith("flush-"):
            (t/"probe.c").write_text(FLUSH)
            subprocess.run(["cc","-Wall","-Wextra","-Werror",str(t/"probe.c"),"-o",str(t/"probe")],check=True)
            env=dict(os.environ)
            if case!="flush-ok":
                error={"flush-enosys":"ENOSYS","flush-eio":"EIO","flush-eintr":"EINTR"}[case]
                body="static int n; if(n++) return 0;" if error=="EINTR" else ""
                (t/"fault.c").write_text("#include <errno.h>\nint fsync(int fd){(void)fd;"+body+"errno="+error+";return -1;}\n")
                subprocess.run(["cc","-shared","-fPIC",str(t/"fault.c"),"-o",str(t/"fault.so")],check=True)
                env["LD_PRELOAD"]=str(t/"fault.so")
            f=t/"scratch"; f.write_bytes(b"CCNN\x00")
            p=subprocess.run(["sh","-c",'exec 3<> "$1"; exec "$2"',"sh",str(f),str(t/"probe")],env=env,timeout=5)
            assert p.returncode==(0 if case in ("flush-ok","flush-eintr") else 1)
            assert f.read_bytes()==b"CCNN\x00"
        else:
            sd=t/"sd"; root=t/"efs"; d=sd/"scan"; d.mkdir(parents=True); root.mkdir()
            (root/"original").write_bytes(b"original unchanged")
            b=t/"bin"; b.mkdir()
            df='echo "/dev/test 31154688 896 31153792 1% $2"'
            if case=="df-header": df='echo "Filesystem Blocks Used Free Capacity Mounted"; '+df
            if case=="df-wrong-root": df='echo "/dev/test 31154688 896 31153792 1% /wrong"'
            if case=="df-invalid-free": df='echo "/dev/test 31154688 896 unknown 1% $2"'
            if case=="df-low-space": df='echo "/dev/test 31154688 896 100 99% $2"'
            write(b/"df","#!/bin/sh\n"+df+"\n")
            write(b/"mount","#!/bin/sh\nexit "+("1" if case=="mount-list-fails" else "0")+"\n")
            rules={"cp-p-fails":("cp",'[ "$1" = -p ] && exit 1'),"cp-fails":("cp",'[ "$1" != -p ] && exit 1'),"mv-f-fails":("mv",'[ "$1" = -f ] && exit 1'),"mv-fails":("mv",'[ "$1" != -f ] && exit 1'),"cat-fails":("cat","exit 1"),"cksum-fails":("cksum","exit 1"),"cksum-corrupt":("cp",'if [ "$1" != -p ]; then echo bad > "$2"; exit 0; fi'),"rm-fails":("rm","exit 1"),"rmdir-fails":("rmdir","exit 1"),"ls-ln-fails":("ls",'[ "$1" = -ln ] && exit 1')}
            if case in rules:
                cmd, rule=rules[case]; write(b/cmd,'#!/bin/sh\n'+rule+'\nexec /usr/bin/'+cmd+' "$@"\n')
            write(t/"probe.sh",PROBE)
            p=subprocess.run(["sh",str(t/"probe.sh"),str(sd),str(d),str(root)],env={**os.environ,"PATH":str(b)+":/usr/bin:/bin"},text=True,capture_output=True,timeout=10)
            print(p.stdout,p.stderr)
            assert p.returncode==(0 if case=="baseline" else 1),(case,p.returncode)
            assert "END_PROBE" in p.stdout
            assert sorted(x.name for x in root.iterdir())==["original"] and (root/"original").read_bytes()==b"original unchanged"
        print("PASS",case,"HOST MODEL ONLY — NOT QNX")
if __name__=="__main__":
    if len(sys.argv)!=2 or sys.argv[1] not in CASES: raise SystemExit("select one case")
    run(sys.argv[1])
