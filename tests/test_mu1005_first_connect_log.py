import importlib.util
from pathlib import Path
import unittest
p=Path(__file__).resolve().parents[1]/"tools/mu1005_first_connect_log.py"
spec=importlib.util.spec_from_file_location("fc",p)
mod=importlib.util.module_from_spec(spec)
spec.loader.exec_module(mod)
class Test(unittest.TestCase):
    def test_queued_is_not_ack(self):
        a=mod.analyze(["FC S4 WIRELESS_CONTROL_QUEUED_ID epoch=7 gen=1 ms=10 rc=17153"])
        self.assertEqual(a["sessions"][0]["observed"],["queued_4301"])
    def test_ack_and_session_separation(self):
        a=mod.analyze(["FC S4 WIRELESS_CONTROL_QUEUED_ID epoch=7 gen=1 ms=10 rc=17153",
                       "FC S4 WIRELESS_CONTROL_ACK epoch=8 gen=1 ms=11 rc=0",
                       "FC S4 WIRELESS_CONTROL_ACK epoch=7 gen=1 ms=12 rc=0",
                       "FC BT NATIVE_OPEN_RESULT gen=1 ms=12 state=2 rc=1"])
        self.assertIn("ack_4301",a["sessions"][0]["observed"])
        self.assertEqual(a["sessions"][1]["observed"],[])
        self.assertEqual(a["sessions"][2]["observed"],["native_open_pending"])
    def test_error_and_unrelated_text(self):
        a=mod.analyze(["+ grep FC BT NATIVE_OPEN_RESULT gen=1 ms=0 state=1 rc=1",
                       "FC S4 MFI_ERROR epoch=7 gen=1 ms=2 rc=-4"])
        self.assertEqual(len(a["sessions"]),1)
        self.assertEqual(a["sessions"][0]["last_error"]["rc"],-4)
    def test_cloud_restore_not_video(self):
        a=mod.analyze(["FC CLOUD WIRED_RESTORE_PENDING epoch=7 gen=1 ms=2 state=8 rc=1",
                       "FC CLOUD RESTORE_CONFIRMED epoch=7 gen=1 ms=4 state=9 rc=-5"])
        self.assertEqual(a["sessions"][0]["observed"],["restore_confirmed","wired_restore_pending"])
        self.assertIsNone(a["sessions"][0]["last_error"])
if __name__=="__main__":unittest.main()
