"""Judge only retained real R472 evidence. No QEMU rerun or OEM installation."""
import re,sys
from pathlib import Path
root=Path(sys.argv[1])
def read(n):
    p=root/n
    if not p.is_file() or p.stat().st_size>16*1024*1024:raise ValueError("missing or oversized "+n)
    return p.read_bytes().replace(b"\r\n",b"\n").replace(b"\r",b"\n").decode("utf-8",errors="replace")
marker="R472_QNX_ARM_FIXED_MODULE_PASS_FILE_FIXTURE_ONLY"
runtime=read("runtime.log");serial=read("serial.log")
assert runtime.splitlines().count(marker)==1,"missing or ambiguous runtime marker"
assert serial.splitlines().count(marker)==1,"missing or ambiguous serial marker"
assert len(re.findall(r"(?m)^Process \d+ \(r472-witness\) exited status=0\.?$",serial))==1,"missing actual exit zero"
assert not re.search(r"(?m)^Process \d+ \(r472-witness\) exited status=[1-9]\d*",serial),"conflicting exit"
assert not re.search(r"(?i)assertion .*failed|r472-witness.*(?:segmentation fault|terminated by signal)",serial),"guest failure"
assert "Machine:" in read("elf.txt") and re.search(r"Machine:\s+ARM\b",read("elf.txt"))
print("R474_RETAINED_QNX_ARM_RUNTIME_PASS_FILE_FIXTURE_ONLY")
print("R474_NO_RERUN_NO_OEM_OWNER_NO_INSTALL")
