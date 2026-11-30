#!/usr/bin/env python3
"""Summarize emitted diagnostic events. Never establish native owner or authentication."""
import argparse
import json
import re
from collections import defaultdict

PAT = re.compile(r"^(?:\d{4}-\d\d-\d\dT\S+ )?FC (BT|S4|CLOUD) ([A-Z0-9_]+) (?:epoch=(\d+) )?gen=(\d+) ms=(\d+) (?:state=(-?\d+) )?rc=(-?\d+)\s*$")
def analyze(lines):
    groups = defaultdict(list)
    for line in lines:
        m = PAT.fullmatch(line.rstrip("\r\n"))
        if not m:
            continue
        kind,event,epoch,gen,ms,state,rc=m.groups()
        groups[(kind,epoch,gen)].append(dict(event=event,ms=int(ms),rc=int(rc)))
    result=[]
    for (kind,epoch,gen), events in groups.items():
        seen=set()
        pending=None
        last_error=None
        for e in events:
            event,rc=e["event"],e["rc"]
            if kind=="BT":
                if event in ("PAIRED_ACL_ADMITTED","USB_RELEASE_ADMITTED"):
                    seen.clear()
                if event=="NATIVE_OPEN_RESULT" and rc==1:
                    seen.add("native_open_pending")
                if event=="IAP2_LINK_READY" and rc==1:
                    seen.add("iap2_link")
                if event=="OWNER_OR_ACL_NOT_ADMITTED" or rc<0:
                    last_error=e
            elif kind=="CLOUD":
                seen.add(event.lower())
                if rc<0 and event not in ("STOPPED","RESTORE_CONFIRMED"):
                    last_error=e
            else:
                if event=="IAP2_LINK_PHASE" and rc==3:
                    seen.add("iap2_link")
                if event=="STOCK_MFI_BIND_RESULT" and rc==0:
                    seen.add("mfi_library_bound")
                if event=="MFI_STAGE" and rc==6:
                    seen.add("mfi_reported_success")
                if event=="PHONE_WIFI_REQUEST_5702":
                    seen.add("wifi_requested")
                if event=="PHONE_AVAILABILITY_4300" and rc==1:
                    seen.add("wireless_offer")
                if event=="WIRELESS_CONTROL_QUEUED_ID":
                    pending=rc if rc in (0x5703,0x4301) else None
                    if pending is not None:
                        seen.add(f"queued_{pending:04x}")
                if event=="WIRELESS_CONTROL_ACK":
                    if pending is not None and rc==0:
                        seen.add(f"ack_{pending:04x}")
                    pending=None
                if event.endswith("_ERROR") or rc<0:
                    last_error=e
        result.append(dict(kind=kind,epoch=epoch,generation=gen,observed=sorted(seen),
                           last_event=events[-1],last_error=last_error,
                           event_count=len(events)))
    return {"sessions":result,
            "scope":"Reported events only; independent native ownership, genuine MFi, receiver/media and vehicle connection are not proven by this parser. BT and S4 groups are not assumed to share identity."}
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("log")
    args=ap.parse_args()
    with open(args.log,encoding="utf-8",errors="replace") as f:
        print(json.dumps(analyze(f),indent=2,ensure_ascii=False))
if __name__=="__main__":
    main()
