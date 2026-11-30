import struct,sys
from original_daemon_elf import needed
# Small sectionless ELF parser fixture; never executed as vendor code.
b=bytearray(512);b[:6]=b"\x7fELF\x01\x01";struct.pack_into("<H",b,18,40)
struct.pack_into("<I",b,28,52);struct.pack_into("<HH",b,42,32,2)
struct.pack_into("<8I",b,52,1,0,0x1000,0,512,512,5,4)
struct.pack_into("<8I",b,84,2,128,0x1080,0,32,32,4,4)
for i,(tag,val) in enumerate([(1,1),(5,0x1100),(10,16),(0,0)]):struct.pack_into("<II",b,128+8*i,tag,val)
b[256:272]=b"\0libexample.so\0\0"
assert needed(b)==["libexample.so"]
struct.pack_into("<I",b,132,99)
try:needed(b)
except ValueError:pass
else:raise AssertionError("invalid offset accepted")
print("SECTIONLESS_ELF_DEPENDENCY_PARSER_PASS")
