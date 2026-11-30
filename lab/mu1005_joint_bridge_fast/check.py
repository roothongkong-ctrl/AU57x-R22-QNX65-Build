"""Exercise the new joint bridge itself with independent TCP peers.
No OEM, MFi, QNX boot, or firmware download. Not a vehicle test."""
import socket,struct,subprocess,sys,time
from contextlib import ExitStack
from pathlib import Path
binary,case=sys.argv[1:3]
def connect(port):
    end=time.monotonic()+4
    while time.monotonic()<end:
        try:
            s=socket.create_connection(("127.0.0.1",port),timeout=1)
            s.settimeout(5);return s
        except OSError:time.sleep(.03)
    raise RuntimeError("listener unavailable")
def frame(kind,data=b"",generation=1):
    return struct.pack("<BBHI",kind,0,len(data),generation)+data
def exact(s,n):
    out=b""
    while len(out)<n:
        b=s.recv(n-len(out))
        if not b:raise EOFError("closed before complete data")
        out+=b
    return out
def back(s,n):
    out=b""
    while len(out)<n:
        kind,reserved,size,generation=struct.unpack("<BBHI",exact(s,8))
        assert (kind,reserved,generation)==(2,0,1) and size>0
        out+=exact(s,size)
    return out
with open("bridge.log","w+") as log:
    p=subprocess.Popen([binary],stdout=log,stderr=subprocess.STDOUT)
    try:
        with ExitStack() as stack:
            phone=stack.enter_context(connect(57342))
            phone.sendall(frame(1,bytes([6,5,4,3,2,1])))
            stock=stack.enter_context(connect(57344))
            if case=="fragmented":
                wire=frame(2,b"fragment-one")+frame(2,b"fragment-two")
                for i in range(0,len(wire),3):
                    phone.sendall(wire[i:i+3]);time.sleep(.005)
                assert exact(stock,24)==b"fragment-onefragment-two"
                stock.sendall(b"return-from-driver")
                assert back(phone,18)==b"return-from-driver"
                phone.sendall(frame(3))
                assert p.wait(timeout=6)==0
            elif case=="stale":
                phone.sendall(frame(2,b"must-not-forward",2))
                assert stock.recv(1)==b""
                assert p.wait(timeout=6)!=0
            elif case=="idle":
                # A normal idle interval must preserve both attached streams.
                time.sleep(3.5)
                assert p.poll() is None,"idle incorrectly closed bridge"
                phone.sendall(frame(2,b"after-idle"))
                assert exact(stock,10)==b"after-idle","idle interval ended live link"
                stock.sendall(b"reply")
                assert back(phone,5)==b"reply"
                phone.sendall(frame(3))
                assert p.wait(timeout=6)==0
            elif case=="partial-timeout":
                phone.sendall(frame(2,b"must-not-forward")[:10])
                assert stock.recv(1)==b""
                assert p.wait(timeout=6)!=0
            else:raise ValueError(case)
        print("R478_NEW_BRIDGE_CASE_PASS",case)
    finally:
        if p.poll() is None:
            p.terminate()
            try:p.wait(timeout=2)
            except subprocess.TimeoutExpired:p.kill();p.wait()
        log.seek(0);print(log.read(),end="")
