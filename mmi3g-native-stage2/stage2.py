#!/usr/bin/env python3
"""New stage only: native fd3 helper and synthetic two-image recovery model.
Not a QNX emulator, not physical power-loss verification, not R12 installer."""
import os, pathlib, tempfile, subprocess, sys
C = r'''/* Development-only: sync inherited descriptor 3; never opens a path.
 * No platform-dependent stat layout, errno numbers or QNX header assumptions.
 * A failed or interrupted fsync is a hard failure, not success. */
extern int fsync(int);
int main(int argc, char **argv) {
    (void)argv;
    if (argc != 1) return 2;
    return fsync(3) == 0 ? 0 : 1;
}
'''
def native(case, t):
    (t/"ccnn_fdflush.c").write_text(C)
    subprocess.run(["cc","-Wall","-Wextra","-Werror",str(t/"ccnn_fdflush.c"),"-o",str(t/"helper")],check=True)
    env=dict(os.environ)
    f=t/"scratch"; f.write_bytes(b"CCNN\0test")
    if case in ("eio","enosys","eintr","enospc"):
        err=case.upper()
        (t/"fault.c").write_text("#include <errno.h>\nint fsync(int fd){(void)fd;errno="+err+";return -1;}\n")
        subprocess.run(["cc","-shared","-fPIC",str(t/"fault.c"),"-o",str(t/"fault.so")],check=True)
        env["LD_PRELOAD"]=str(t/"fault.so")
    if case=="badfd":
        p=subprocess.run(["sh","-c",'exec 3>&-; exec "$1"',"sh",str(t/"helper")],env=env,timeout=5)
    elif case=="directory":
        # Linux can open directories as descriptors. Target QNX remains unverified.
        fd=os.open(t,os.O_RDONLY)
        try:
            p=subprocess.run(["sh","-c",'exec 3<&"$1"; exec "$2"',"sh",str(fd),str(t/"helper")],pass_fds=(fd,),env=env,timeout=5)
        finally: os.close(fd)
    else:
        p=subprocess.run(["sh","-c",'exec 3<> "$1"; shift; exec "$@"',"sh",str(f),str(t/"helper")]+(["unexpected"] if case=="badargs" else []),env=env,timeout=5)
    expected=0 if case in ("file","directory") else 2 if case=="badargs" else 1
    assert p.returncode==expected,(case,p.returncode)
    assert f.read_bytes()==b"CCNN\0test"
class Interrupted(Exception): pass
OLD=(b"original A",b"original B")
NEW=(b"skin A",b"skin B")
def write_sync(p,b):
    with p.open("wb") as f:
        f.write(b); f.flush(); os.fsync(f.fileno())
def sync_dir(p):
    fd=os.open(p,os.O_RDONLY)
    try: os.fsync(fd)
    finally: os.close(fd)
def txn(case,t):
    d=t/"flash"; b=t/"sd-backup"; i=d/"internal"; d.mkdir(); b.mkdir()
    names=("9366.png","9420.png")
    for n,v in zip(names,OLD): write_sync(d/n,v)
    state=[]
    def point(n):
        state.append(n)
        if case==str(n): raise Interrupted(n)
    def verify(folder, expected):
        return all((folder/n).is_file() and (folder/n).read_bytes()==v for n,v in zip(names,expected))
    def recover():
        pending=i/"pending"
        if pending.exists():
            # Never restore unknown or corrupted backup.
            assert verify(i,OLD) and verify(b,OLD)
            for n,v in zip(names,OLD):
                write_sync(d/(n+".stage"),v)
                os.replace(d/(n+".stage"),d/n); sync_dir(d)
            assert verify(d,OLD)
            pending.unlink(); sync_dir(i)
        for n in names:
            p=d/(n+".stage")
            if p.exists(): p.unlink()
        sync_dir(d)
    try:
        write_sync(b/names[0],OLD[0]); point(1)
        write_sync(b/names[1],OLD[1]); sync_dir(b); point(2)
        assert verify(b,OLD); i.mkdir(); sync_dir(d); point(3)
        write_sync(i/names[0],OLD[0]); point(4)
        write_sync(i/names[1],OLD[1]); sync_dir(i); point(5)
        assert verify(i,OLD); write_sync(i/"pending",b"pending"); sync_dir(i); point(6)
        write_sync(d/(names[0]+".stage"),NEW[0]); point(7)
        write_sync(d/(names[1]+".stage"),NEW[1]); sync_dir(d); point(8)
        os.replace(d/(names[0]+".stage"),d/names[0]); sync_dir(d); point(9)
        os.replace(d/(names[1]+".stage"),d/names[1]); sync_dir(d); point(10)
        assert verify(d,NEW); point(11)
        (i/"pending").unlink(); sync_dir(i); point(12)
    except Interrupted:
        recover()
    assert verify(d,NEW if case in ("12","complete") else OLD)
    assert not (i/"pending").exists()
    assert not any(d.glob("*.stage"))
    print("checkpoint history",state)
if __name__=="__main__":
    case=sys.argv[1]
    with tempfile.TemporaryDirectory() as tmp:
        if case.startswith("fd-"): native(case[3:],pathlib.Path(tmp))
        else: txn(case,pathlib.Path(tmp))
    print("PASS",case,"HOST ONLY")
