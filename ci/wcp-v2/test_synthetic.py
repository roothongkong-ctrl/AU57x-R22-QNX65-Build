from collections import Counter
from pathlib import Path
import os,re,shutil,subprocess,tempfile,unittest

BASE=Path(__file__).resolve().parent
DIST=BASE/'supplement-v2'
VALID=re.compile(rb'(?:(?:Jan|Feb|Mar|Apr|May|Jun|Jul|Aug|Sep|Oct|Nov|Dec) [0-9]{1,2} [0-9]{2}:[0-9]{2}:[0-9]{2}\|(?:SI|DIO|AirPlay|Bluetooth|mm-ipod|unknown)\|[A-Z0-9_]+|COUNT=[0-9]+|TRUNCATED)')
def events(data):
    assert all(VALID.fullmatch(x) for x in data.splitlines())
    return Counter(x for x in data.splitlines() if b'|' in x)

class Test(unittest.TestCase):
    def setUp(self):
        self.t=tempfile.TemporaryDirectory(); self.addCleanup(self.t.cleanup)
        d=Path(self.t.name)
        self.root=d/'sd1'
        shutil.copytree(DIST,self.root)
        self.out=self.root/'AU57X_WCP_SESSION_V2_LOG'
        self.entries=self.root/'mod'/'custom.sh'
        self.mmx=d/'mmx'; self.mmx.mkdir()
        self.bin=d/'bin'; self.bin.mkdir()
        self.log=d/'existing-log'; self.log.write_text('')
        self.fake('uname','echo QNX')
        self.fake('sloginfo','[ "${SOURCE_FAIL:-0}" = 0 ] || exit 1\n/bin/cat "$TEST_LOG"')
        self.fake('pidin','[ "${PROCESS_FAIL:-0}" = 0 ] || exit 1\necho " 12 mm-ipod -t usbdevice secret-payload"')
        self.fake('printf','exit 44'); self.fake('awk','exit 44')
        for prog in ('mkdir',): (self.bin/prog).symlink_to(shutil.which(prog))
        s=self.entries.read_text()
        s=re.sub(r'^PATH=.*$', f'PATH={self.bin}', s, flags=re.M)
        s=s.replace('/mnt/app/eso/hmi/lsd',str(self.mmx)).replace('/fs/sda0', str(self.root))
        self.entries.write_text(s)
    def fake(self,name,cmd):
        f=self.bin/name; f.write_text('#!/bin/sh\n'+cmd+'\n'); f.chmod(0o700)
    def run_sd(self,**env):
        return subprocess.run(['/bin/dash',str(self.entries)],capture_output=True,text=True,env=dict(os.environ,TEST_LOG=str(self.log),**env))
    def saved(self):
        self.assertEqual(self.run_sd().returncode,0)
        return self.out/'before'
    def test_old_ring_wifi_only_and_wired_control(self):
        previous = (
            'Jan 01 01:34:38 [si] CARPLAYVERIFIED\n'
            'Jan 01 01:34:39 [AirPlay] AirPlayReceiverSessionStart\n'
        )
        self.log.write_text(previous)
        baseline = events((self.saved()/'events.txt').read_bytes())
        self.log.write_text(previous + 'Jan 01 01:35:39 wlan joined access point\n')
        self.assertEqual(self.run_sd().returncode,0)
        after = self.out/'after'
        self.assertEqual(events((after/'events.txt').read_bytes())-baseline,Counter())
        shutil.rmtree(after)
        self.log.write_text(previous + 'Jan 01 01:36:39 [si] CARPLAYVERIFIED\n'
                                      + 'Jan 01 01:36:40 [AirPlay] AirPlayReceiverSessionStart\n')
        self.assertEqual(self.run_sd().returncode,0)
        control=events((after/'events.txt').read_bytes())-baseline
        self.assertEqual({x.split(b'|')[-1] for x in control},
                         {b'CARPLAY_STATE_SIGNAL',b'RECEIVER_START_SIGNAL'})
        self.assertTrue((after/'process.ok').is_file())
        self.assertIn(b'USB_IAP2',(after/'process.txt').read_bytes())
    def test_wireless_synthetic_and_no_overwrite(self):
        self.log.write_text('Dec 03 00:00:00 [AirPlay] AirPlayReceiverSessionStart oldphone\n')
        old=self.saved()
        self.log.write_text(self.log.read_text()+'Dec 03 00:00:20 [bluetooth] iAP2 RFCOMM private MAC=aa:bb:cc:dd:ee:ff\nDec 03 00:00:21 [dio] MFi authentication failed secret\n')
        self.assertIn('CAPTURE SAVED',self.run_sd().stdout)
        report=self.out/'after'/'events.txt'; prev=report.read_bytes()
        delta=events(prev)-events((old/'events.txt').read_bytes())
        self.assertEqual(set(x.split(b'|')[-1] for x in delta),{b'IAP2_BT_TRANSPORT_SIGNAL',b'AUTH_FAILURE_SIGNAL'})
        for token in (b'aa:bb',b'oldphone',b'secret',b'MAC='): self.assertNotIn(token,prev)
        self.assertIn(b'USB_IAP2',(self.out/'after'/'process.txt').read_bytes())
        self.assertNotIn(b'secret',(self.out/'after'/'process.txt').read_bytes())
        self.assertIn('STOP',self.run_sd().stdout)
        self.assertEqual(report.read_bytes(),prev)
    def test_no_log_preserves_incomplete_baseline(self):
        self.log.write_text('Dec 03 00:00:01 [dio] MFi auth complete\n')
        self.assertIn('STOP: system log unavailable',self.run_sd(SOURCE_FAIL='1').stdout)
        self.assertIn('STOP: incomplete baseline preserved',self.run_sd().stdout)
        self.assertFalse((self.out/'before'/'complete').exists())
    def test_optional_process_is_explicitly_missing(self):
        self.assertEqual(self.run_sd(PROCESS_FAIL='1').returncode,0)
        self.assertFalse((self.out/'before'/'process.ok').exists())
        self.assertTrue((self.out/'before'/'log.ok').exists())
    def test_log_bound(self):
        self.log.write_text('Dec 03 00:00:01 [dio] MFi auth complete\n'*2001)
        data=(self.saved()/'events.txt').read_bytes()
        self.assertIn(b'COUNT=2001\nTRUNCATED\n',data)
        self.assertEqual(sum(events(data).values()),2000)
    def test_missing_marker_and_nonqnx_both_stop(self):
        (self.root/'AU57X_WCP_SESSION_V2').unlink()
        self.assertIn('STOP: marker missing',self.run_sd().stdout)
        self.assertFalse(self.out.exists())
        self.fake('uname','echo Linux')
        self.assertIn('STOP: QNX only', self.run_sd().stdout)
    def test_result_symlink_guard(self):
        self.out.symlink_to(self.mmx)
        self.assertIn('STOP: invalid SD1 result path',self.run_sd().stdout)
        self.assertEqual(list(self.mmx.iterdir()),[])
if __name__=='__main__':unittest.main(verbosity=2)
