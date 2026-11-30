#!/usr/bin/env python3
"""Host wrapper fixtures only; no QNX/vehicle hardware access."""
import os, pathlib, subprocess, tempfile, hashlib
src=pathlib.Path("lab/mu1005_sd_r466/custom.sh").read_text()
stock=pathlib.Path("lab/mu1005_stock_reuse/observe.sh").read_text()
for case in ("normal","multiple-pids","bad-hash","existing-result","ram-exists","wrong-system"):
    with tempfile.TemporaryDirectory() as d:
        root=pathlib.Path(d)
        sd=root/"sd"; p=sd/"mod/r466"; p.mkdir(parents=True)
        ram=root/"ram"; ram.mkdir(); target=ram/"r466-observe"
        system=root/"stock"; system.touch()
        if case=="wrong-system": system.unlink()
        fake=root/"bin";fake.mkdir()
        pidin=fake/"pidin"
        pidin.write_text("#!/bin/sh\ncase \"$*\" in *' ar') printf '42 btstack\\n"+("43 btstack\\n" if case=="multiple-pids" else "42 btstack\\n")+"';; *' fds') echo '/dev/i2c8';; esac\n")
        pidin.chmod(0o755)
        helper=p/"bt-live-observe"
        helper.write_text("#!/bin/sh\n[ \"$1\" = 42 ] || exit 3\necho FIXTURE_OBSERVER_CALLED\n")
        (p/"observe_stock.sh").write_text(stock)
        (p/"SHA256SUMS").write_text("".join(hashlib.sha256((p/n).read_bytes()).hexdigest()+"  "+n+"\n" for n in ("bt-live-observe","observe_stock.sh")))
        if case=="bad-hash": helper.write_text("corrupt\n")
        out=sd/"R466-result.txt"
        if case=="existing-result": out.write_text("preserve\n")
        if case=="ram-exists": target.mkdir(); (target/"keep").write_text("preserve")
        wrapper=root/"custom.sh"
        wrapper.write_text(src.replace("/net/mmx/fs/sda0",str(sd)).replace("/fs/sda0",str(sd)).replace("/ramdisk/r466-observe",str(target)).replace("/eso/bin/apps/btstack",str(system)))
        r=subprocess.run(["sh",str(wrapper)],env={**os.environ,"PATH":str(fake)+":"+os.environ["PATH"]},capture_output=True,text=True,timeout=15)
        log=out.read_text() if out.exists() else ""
        if case=="normal":
            assert r.returncode==0 and "FIXTURE_OBSERVER_CALLED" in log and "R466_READ_ONLY_END" in log and not target.exists(),(r,log)
        elif case=="multiple-pids":
            assert r.returncode==0 and "BTSTACK_PID_NOT_UNIQUE" in log and "FIXTURE_OBSERVER_CALLED" not in log and not target.exists()
        elif case=="bad-hash":
            assert r.returncode!=0 and "PACKAGE_CHECKSUM_FAILED" in log and not target.exists()
        elif case=="existing-result":
            assert r.returncode!=0 and log=="preserve\n" and not target.exists()
        elif case=="ram-exists":
            assert r.returncode!=0 and (target/"keep").read_text()=="preserve" and "RAM_DIRECTORY_UNAVAILABLE" in log
        else:
            assert r.returncode!=0 and not out.exists() and not target.exists()
        print("R466_HOST_WRAPPER_PASS",case)
