"""R105.364: review-only launch plan for the unchanged original DIO.
No process execution, hardware access, credentials, or production activation.
"""
import json
import re
import unittest

DIO="/mnt/app/eso/bin/apps/dio_manager"
CWD="/mnt/app/eso/bin/apps"
CONFIG="/etc/eso/production"
MDNS="/mnt/app/armle/usr/sbin/mdnsd"
RESERVED={"LD_PRELOAD","WCP_DIO_WIRELESS","WCP_IAP_AIRPLAY",
          "IPL_CONFIG_DIR_DIO_MANAGER","MDNS_DIRECTLINK_IFACE"}

def plan(*, epoch, owner_epoch, wired_idle, dio_absent, mdns_running,
         hotspot_ready, iface, base_env):
    if not isinstance(epoch,int) or isinstance(epoch,bool) or epoch<=0 or owner_epoch!=epoch:
        raise ValueError("stale owner")
    if wired_idle is not True or dio_absent is not True or hotspot_ready is not True:
        raise ValueError("original service not available")
    if type(mdns_running) is not bool or iface!="uap0":
        raise ValueError("unknown service/interface")
    if not isinstance(base_env,dict):
        raise ValueError("unknown environment")
    for key in base_env:
        if not isinstance(key,str) or not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*",key) or key in RESERVED:
            raise ValueError("ambiguous launch environment")
    # Deliberately do not copy values (which can contain private identifiers)
    # or insert unverified donor preload / WCP flags into an OEM process.
    return {"epoch":epoch,"cwd":CWD,"argv":[DIO],
            "original_environment_names":sorted(base_env),
            "candidate_config_dir":CONFIG,
            "candidate_mdns":{"path":MDNS,"interface":iface,
                "action":"retain_existing" if mdns_running else "requires_original_owner_start"},
            "donor_only_flags":["WCP_DIO_WIRELESS","WCP_IAP_AIRPLAY"],
            "association_required_for_plan":False,
            "authorized_to_spawn":False,"installable":False}

class Tests(unittest.TestCase):
    def args(self):
        return dict(epoch=7,owner_epoch=7,wired_idle=True,dio_absent=True,
                    mdns_running=True,hotspot_ready=True,iface="uap0",base_env={"PATH":"not published"})
    def test_before_association(self):
        p=plan(**self.args())
        self.assertEqual(p["argv"],[DIO])
        self.assertEqual(p["cwd"],CWD)
        self.assertFalse(p["association_required_for_plan"])
        self.assertFalse(p["authorized_to_spawn"])
        self.assertNotIn("not published",json.dumps(p))
    def test_mdns_existing_and_missing(self):
        a=self.args()
        self.assertEqual(plan(**a)["candidate_mdns"]["action"],"retain_existing")
        a["mdns_running"]=False
        self.assertEqual(plan(**a)["candidate_mdns"]["action"],"requires_original_owner_start")
    def test_reject_unsafe_states(self):
        for k,v in [("owner_epoch",6),("epoch",0),("wired_idle",False),
                    ("dio_absent",False),("hotspot_ready",False),("mdns_running",None),
                    ("iface","carplay0"),("base_env",{"LD_PRELOAD":"other"})]:
            with self.subTest(k=k):
                a=self.args();a[k]=v
                with self.assertRaises(ValueError):plan(**a)
if __name__=="__main__":
    unittest.main()
