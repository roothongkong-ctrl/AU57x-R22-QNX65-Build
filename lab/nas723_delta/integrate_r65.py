#!/usr/bin/env python3
"""R65 review only; input a copy of the extracted R52 package, not a live device."""
from pathlib import Path
import hashlib,sys
EXPECTED={'transaction.sh':'675d947ea4d72ffb9faa11748a9ea11da29531f62a4ec14a4e97cbe653a0b538','transaction_core.sh':'0db91b5020cc37cebcd7b5b1a42f0fad40f6465c6b01b0e670e78e548c4e055a'}
def replace_once(s,old,new):
    if s.count(old)!=1: raise ValueError('unexpected anchor '+old)
    return s.replace(old,new)
def integrate(p):
    p=Path(p)
    scripts={n:(p/n).read_bytes() for n in EXPECTED}
    for n,b in scripts.items():
        if hashlib.sha256(b).hexdigest()!=EXPECTED[n]: raise ValueError('unexpected R52 '+n)
    a=scripts['transaction.sh'].decode('utf-8');c=scripts['transaction_core.sh'].decode('utf-8')
    anchor='[ "$MODE" != add ] || ms29_verify_payload "$PKG" || fail \'payload verification failed\''
    a=replace_once(a,anchor,anchor+'''
# R65 review: no writes until the fixed-path KZB hook accepts the live fingerprint.
for t in df ls; do command -v "$t" >/dev/null 2>&1 || fail "missing $t"; done
regular "$PKG/kzb_transaction_r64.sh" || fail 'missing KZB hook'
. "$PKG/kzb_transaction_r64.sh"
kzb_preflight || fail 'KZB preflight; no resource writes' ''')
    anchor='    ms40_legacy_partial "$JAR" "$IMGDIR" "$LEGACY" || fail \'unrecognized legacy assets; no write\''
    a=replace_once(a,anchor,'    [ "$KZB_HAVE" = "$KZB_BASE" ] || fail \'legacy ownership with modified KZB; use matched recovery\'\n'+anchor)
    anchor='# R31 verified transaction, with fixed per-resource paths and J9 checksums.\n. "$PKG/transaction_core.sh"'
    a=replace_once(a,anchor,"# R65 review: prepare verified KZB staging before live resource transaction.\nkzb_prepare || fail 'KZB prepare'\n"+anchor)
    anchor='[ "$live" = "$(expected_pairs "$target")" ] || fail \'live verify\''
    c=replace_once(c,anchor,anchor+'''
# R65: journal is durable, HMI boot disabled, regular assets verified.
# On failure leave journal and disabled boot intact for matched resume/recovery.
kzb_commit || fail 'KZB commit; use matched recovery or resume'
point kzb''')
    for n,s in [('transaction.sh',a),('transaction_core.sh',c)]: (p/n).write_text(s,encoding='utf-8')
if __name__=='__main__': integrate(sys.argv[1])
