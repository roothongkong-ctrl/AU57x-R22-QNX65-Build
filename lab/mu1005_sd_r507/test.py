#!/usr/bin/env python3
"""Host fixtures only, no QNX or hardware."""
import os, pathlib, subprocess, tempfile, hashlib, sys
base=pathlib.Path("lab/mu1005_sd_r507")
def write(p,s):
    p.write_text(s);p.chmod(0o755)
def fixture(root):
    fake=root/"bin";fake.mkdir()
    write(fake/"pidin",'''#!/bin/sh
case "$*" in
 *" ar") echo "42 btstack";;
 *" fds") echo "42 /dev/i2c8 /dev/ipod0 SECRET_FD";;
 *" mem") echo "0x12345678 /lib/libairplay.so PRIVATE_MEMORY";;
 *) exit 2;;
esac
''')
    write(fake/"netstat",'''#!/bin/sh
echo "tcp 0 0 192.0.2.33.5000 *.* LISTEN"
echo "tcp 0 0 192.0.2.44.15000 *.* ESTABLISHED"
''')
    write(fake/"sleep","#!/bin/sh\nexit 0\n")
    return dict(os.environ,PATH=str(fake)+":"+os.environ["PATH"])
def sample_test():
    with tempfile.TemporaryDirectory() as tmp:
        root=pathlib.Path(tmp);env=fixture(root)
        r=subprocess.run(["sh",str(base/"snapshot.sh")],env=env,capture_output=True,text=True,check=True,timeout=10)
        s=r.stdout
        assert "FD_CANDIDATE mm-ipod /dev/i2c8" in s
        assert "MAPPING_CANDIDATE dio_manager libairplay.so" in s
        assert "TCP_LISTEN_CANDIDATE_5000=1" in s and "TCP_LISTEN_CANDIDATE_15000=0" in s
        for secret in ("SECRET_FD","PRIVATE_MEMORY","0x12345678","192.0.2.33"):assert secret not in s
        print("R507_SAMPLE_REDACTION_PASS")
def wrapper_test():
    for case in ("normal","bad-hash","existing-result","ram-exists","wrong-system"):
        with tempfile.TemporaryDirectory() as tmp:
            root=pathlib.Path(tmp);env=fixture(root)
            sd=root/"sd";p=sd/"mod/r507";p.mkdir(parents=True)
            ram=root/"ram";ram.mkdir();target=ram/"r507-observe"
            stock=root/"stock";stock.touch()
            if case=="wrong-system":stock.unlink()
            write(p/"bt-live-observe",'#!/bin/sh\n[ "$1" = 42 ] || exit 2\necho FIXTURE_BT_SNAPSHOT\n')
            (p/"snapshot.sh").write_text((base/"snapshot.sh").read_text())
            (p/"SHA256SUMS").write_text("".join(hashlib.sha256((p/n).read_bytes()).hexdigest()+"  "+n+"\n" for n in ("bt-live-observe","snapshot.sh")))
            if case=="bad-hash":(p/"snapshot.sh").write_text("corrupt")
            out=sd/"R507-result.txt"
            if case=="existing-result":out.write_text("preserve")
            if case=="ram-exists":target.mkdir();(target/"keep").touch()
            wrapper=root/"custom.sh"
            wrapper.write_text((base/"custom.sh").read_text().replace("/net/mmx/fs/sda0",str(sd)).replace("/fs/sda0",str(sd)).replace("/ramdisk/r507-observe",str(target)).replace("/eso/bin/apps/btstack",str(stock)))
            r=subprocess.run(["sh",str(wrapper)],env=env,capture_output=True,text=True,timeout=15)
            log=out.read_text() if out.exists() else ""
            if case=="normal":
                assert r.returncode==0 and log.count("R507_SAMPLE ")==4 and log.count("FIXTURE_BT_SNAPSHOT")==2 and "R507_READ_ONLY_END_NOT_INSTALL" in log and not target.exists(),(r,log)
            elif case=="bad-hash":assert r.returncode and "PACKAGE_CHECKSUM_NOT_VERIFIED" in log and not target.exists()
            elif case=="existing-result":assert r.returncode and log=="preserve" and not target.exists()
            elif case=="ram-exists":assert r.returncode and (target/"keep").exists() and "RAM_DIRECTORY_UNAVAILABLE" in log
            else:assert r.returncode and not out.exists() and not target.exists()
            print("R507_WRAPPER_PASS",case)
if __name__=="__main__":
    {"sample":sample_test,"wrapper":wrapper_test}[sys.argv[1]]()
