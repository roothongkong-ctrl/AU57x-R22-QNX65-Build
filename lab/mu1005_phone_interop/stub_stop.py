# GPL-3.0-only. Test-only observer of completion; sends STOP to the probe's
# own stub receiver only after our actual control server has acknowledged 4301.
import socket,struct,sys,time
from pathlib import Path
p=Path(sys.argv[1]);deadline=time.monotonic()+75
while time.monotonic()<deadline:
    if p.exists() and "AU57X_LUKA_HOST_INTEROP_PASS_TEST_ONLY" in p.read_text():
        break
    time.sleep(.1)
else: raise SystemExit("control-server completion missing")
def request(op):
    b=b"CPRX"+bytes([2,op,0,0])+struct.pack("<IHH",1,5000,0)
    with socket.create_connection(("127.0.0.1",57343),timeout=3) as s:
        s.sendall(b)
        out=b""
        while len(out)<8:
            c=s.recv(8-len(out))
            if not c:raise RuntimeError("short stub response")
            out+=c
        assert out==b"CPRA\x02\x00\x00\x00",out
request(1)
request(2)
print("UPSTREAM_STUB_RECEIVER_STOP_COMPLETED_NOT_REAL_MEDIA")
