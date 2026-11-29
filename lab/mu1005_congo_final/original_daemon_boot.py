#!/usr/bin/env python3
"""Drive U-Boot by real serial output instead of blind sleeps.
The isolated QNX guest has no network or physical vehicle devices."""
import os,re,selectors,subprocess,sys,time
from pathlib import Path
bios,fat,log=sys.argv[1:]
cmd=["qemu-system-arm","-M","virt","-m","256","-cpu","cortex-a15",
     "-bios",bios,"-drive","file=fat:rw:"+fat+",format=raw,media=disk",
     "-nic","none","-display","none","-monitor","none","-serial","stdio"]
prompt=re.compile(rb"(?:^|[\r\n])=>[ \t]*")
with open(log,"wb") as f:
    q=subprocess.Popen(cmd,stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,bufsize=0)
    sel=selectors.DefaultSelector()
    sel.register(q.stdout,selectors.EVENT_READ)
    def send(x):
        q.stdin.write(x);q.stdin.flush()
    def read(deadline):
        if q.poll() is not None:return b""
        if not sel.select(max(0,min(.20,deadline-time.monotonic()))):return b""
        b=os.read(q.stdout.fileno(),65536)
        if b:f.write(b);f.flush()
        return b
    def wait_for(pattern,secs,interrupt=False):
        deadline=time.monotonic()+secs;buf=b"";next_key=0
        while time.monotonic()<deadline and q.poll() is None:
            buf+=read(deadline)
            if pattern.search(buf):return buf
            if interrupt and b"Hit any key to stop autoboot" in buf and time.monotonic()>=next_key:
                send(b" ");next_key=time.monotonic()+.20
        raise RuntimeError("serial stage timeout: "+pattern.pattern.decode("ascii","replace"))
    try:
        wait_for(prompt,30,True)
        send(b"virtio scan\n")
        wait_for(prompt,15)
        send(b"fatload virtio 0:1 0x40200000 ifs.bin\n")
        loaded=wait_for(prompt,20)
        if not re.search(rb"\b[1-9][0-9]* bytes read\b",loaded):
            raise RuntimeError("IFS was not loaded")
        send(b"go 0x40200000\n")
        wait_for(re.compile(rb"@@QNXRUN-END@@"),40)
        # Drain the actual kernel exit-status line after the script's marker.
        end=time.monotonic()+1
        while time.monotonic()<end:read(end)
    except (RuntimeError,BrokenPipeError) as e:
        print("QNX_SERIAL_BOOT:",e,file=sys.stderr)
        sys.exit(2)
    finally:
        sel.close()
        if q.poll() is None:
            q.terminate()
            try:q.wait(timeout=3)
            except subprocess.TimeoutExpired:q.kill();q.wait()
