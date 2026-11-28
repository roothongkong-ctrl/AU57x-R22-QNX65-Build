#!/usr/bin/env python3
"""Minimal MU1005-specific change to the pinned upstream controller.
Keep actual native app/state on the wire. Never invent a DIO PID."""
from pathlib import Path
import sys
root=Path(sys.argv[1])
p=root/"si_controller.c";h=root/"si_controller.h"
s=p.read_text();t=h.read_text()
def replace_once(s,a,b):
 if s.count(a)!=1:raise ValueError("pinned controller context mismatch")
 return s.replace(a,b,1)
s=replace_once(s,"static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;",
"""static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
/* Owner-only observer: 0 retired, 1 pending/held, -1 uncertain.
 * A held native session is not a connected state. */
static int (*mu_deferred)(void*,uint32_t);
void si_control_set_mu_deferred(int (*fn)(void*,uint32_t)){mu_deferred=fn;}
""")
s=replace_once(s,"int alive=pid && control.ops.alive(ctx,pid);","""int alive=pid && control.ops.alive(ctx,pid);
    int deferred=active&&mu_deferred?mu_deferred(ctx,active->id):0;""")
s=replace_once(s,"if (active && state.app==-1 && !alive) {","if (active && state.app==-1 && !alive && deferred==0) {")
s=replace_once(s,"uint32_t id=p->removing && p->id!=state.device?p->id:0;",
"uint32_t id=p->removing && p->id!=state.device && !(p==active&&deferred!=0)?p->id:0;")
s=replace_once(s,"int already=control.native.app!=-1 && control.native.device==id;","""int already=control.native.app!=-1 && control.native.device==id;
    int deferred_candidate=control.active==id && id && control.native.app==-1;
    int held=0;""")
s=replace_once(s,"    if (result==SI_OK) {\n        switch (r.operation) {","""    if(result==SI_OK && deferred_candidate && mu_deferred)
        held=mu_deferred(ctx,id);
    if(held<0 && r.operation!=SI_SNAPSHOT && r.operation!=SI_HELLO)
        result=SI_UNAVAILABLE;
    if (result==SI_OK) {
        switch (r.operation) {""")
s=replace_once(s,"if (!already) result=control.ops.activate(ctx,id,0);","if (!already && !held) result=control.ops.activate(ctx,id,0);")
s=replace_once(s,"            if (already) {\n                if (r.operation!=SI_CANCEL)","            if (already || held) {\n                if (r.operation!=SI_CANCEL)")
t=replace_once(t,"void si_control_tick(void *native_context);","void si_control_tick(void *native_context);\nvoid si_control_set_mu_deferred(int (*fn)(void*,uint32_t));")
p.write_text(s);h.write_text(t)
