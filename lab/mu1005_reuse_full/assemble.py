#!/usr/bin/env python3
"""Package existing source-built research artifacts, without building or starting services."""
import hashlib,json,stat,struct,sys,zipfile
from pathlib import Path
root=Path(__file__).resolve().parents[2]
spec=json.loads((Path(__file__).parent/"components.json").read_text())
inputs=Path(sys.argv[1]);dest=Path(sys.argv[2])
payload={}
def add(name,p):
    assert p.is_file() and not p.is_symlink(),str(p)
    assert name not in payload
    data=p.read_bytes()
    assert 0<len(data)<32*1024*1024
    payload[name]=data
def sha(b):return hashlib.sha256(b).hexdigest()
for c in spec["components"]:
    d=inputs/c["role"]
    matches=[p for p in d.rglob(c["binary"]) if p.is_file() and not p.is_symlink()]
    assert len(matches)==1,(c["role"],c["binary"],matches)
    p=matches[0];data=p.read_bytes()
    assert data[:6]==b"\x7fELF\x01\x01" and len(data)>52
    typ,mach=struct.unpack_from("<HH",data,16)
    # PIE is acceptable for the independently launched daemon, never for a
    # shared library replacement unless the original artifact says so.
    assert mach==40 and (typ==c["elf_type"] or c["role"]=="daemon" and typ==3)
    add("review-components/"+c["role"]+"/"+p.name,p)
    c["binary_sha256"]=sha(data)
    for name in ("LICENSE","LICENSE.md","COPYING","STATUS.txt","elf.txt","elf.log","daemon.sha256","combined-port.diff"):
        files=[q for q in d.rglob(name) if q.is_file() and not q.is_symlink()]
        assert len(files)<=1,(c["role"],name)
        if files:add("provenance/"+c["role"]+"/"+name,files[0])
# Lua source and licensing remain pinned to the same upstream revision.
add("provenance/LuKa-LICENSE",root/"third_party/luka-dev/mib2q-carplay-rgi/UPSTREAM.md")
for name in ("backup.sh","recover.sh","congo_port_table.json","config_transaction.sh","stock_config_apply.sh"):
    add("review-recovery/"+name,root/"integration/mu1005_vehicle_stage"/name)
add("observation/observe.sh",root/"lab/mu1005_owner_snapshot/observe.sh")
payload["README_CN.txt"]=("""MU1005 完整路线集中包（仅研发复核，禁止装车）
现成完整上游 LuKa iAP2 守护程序 + 最新 MU1005 原厂 BT 适配 + 原厂 DIO 适配；不重复编译。
Congo 公开发行包仅含已编译二进制、脚本及文档，当前不具备对其全部 C 源码直接重编译的条件。
三个组件仍未完成真实 OEM owner 绑定；不代表可运行系统，不要同时启用备用路线。
备份和恢复仅覆盖既有脚本明确注明的范围；不是完整实车恢复方案。
本包无 MIB 自动入口，无车机写入或启动步骤。禁止装车。原厂有线与 MFi 保留。
上游源码及许可见 manifest.json；原厂固件和 Congo 未适配二进制不在包中。
""").encode()
spec["files"]=[{"path":n,"sha256":sha(v),"bytes":len(v)} for n,v in sorted(payload.items())]
payload["manifest.json"]=(json.dumps(spec,indent=2,ensure_ascii=False)+"\n").encode()
with zipfile.ZipFile(dest,"x",zipfile.ZIP_DEFLATED) as z:
    for name,data in sorted(payload.items()):z.writestr(name,data)
with zipfile.ZipFile(dest) as z:
    assert z.testzip() is None
    for r in spec["files"]:assert sha(z.read(r["path"]))==r["sha256"]
print("R105328_EXISTING_THREE_ARM_COMPONENTS_PACKAGED_NO_INSTALL",len(spec["files"]))
