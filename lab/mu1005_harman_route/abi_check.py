"""Generate compile-time comparison against existing audited MU1005 ELF data."""
import json
from pathlib import Path
d=json.loads(Path("docs/R105_STEP03_MM_IPOD_PLUGIN_LOADER_AUDIT.json").read_text())
assert d["target"].startswith("MHI2_CN_AU57x_K1006_2/MU1005")
u=d["usbdevice_plugin"]
print('#include "ipod_transport_v2.h"')
print('ABI_ASSERT(mu1005_module, sizeof(struct ipod_module_v2)==%d);' % u["ipod_module_symbol"]["size"])
print('ABI_ASSERT(mu1005_context, sizeof(struct ipod_transport_v2)==%d);' % u["transport_context_symbol"]["size"])
print('ABI_ASSERT(mu1005_major, (IPOD_TRANSPORT_V2_VERSION >> 8)==%d);' % u["descriptor_type_major"])
for field,v in u["context_slots"].items():
    field={"get_link_params":"link_params"}.get(field,field)
    print("ABI_ASSERT(mu1005_%s, offsetof(struct ipod_transport_v2,%s)==%s);"%(field,field,v["offset"]))
