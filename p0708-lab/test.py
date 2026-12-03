from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import tempfile, subprocess, os, shutil, json, sys
P=Path(__file__).resolve().parent
ORIG=b'original picture'; NEW=b'new picture'; JXE=b'unchanged JXE'
CASES=['install','repeat','restore_internal','restore_sd','restore_already','backup_sd_fail','backup_internal_fail','stage_fail','rename_fail','readback_fail','mount_fail','remount_fail','missing_image','missing_payload','conflicting_backups','restore_stale_stage','restore_missing_target','restore_stage_original','restore_no_backup','restore_fail_retry']
def check(case):
 with tempfile.TemporaryDirectory(prefix='p0708-') as d:
  t=Path(d); b=t/'bin'; b.mkdir(); fs=t/'fs'; persist=t/'persist'; persist.mkdir(); sd=t/'sd'; sd.mkdir(); sd2=t/'sd2'; sd2.mkdir()
  j=fs/'lsd/images/HMISystemD4/8088.png'; j.parent.mkdir(parents=True);j.write_bytes(ORIG)
  live=t/'live';live.symlink_to(j.parent); untouched=fs/'lsd/jxe/lsd.jxe';untouched.parent.mkdir();untouched.write_bytes(JXE)
  (sd/'skin').mkdir();(sd/'skin/8088.png').write_bytes(NEW)
  I=persist/'CCNN-P0708-R4'; B=sd/'P0708-backup-R4'; B2=sd2/'P0708-backup-R4'; stage=Path(str(j)+'.ccnn-r5-stage')
  wrappers={'mount':'''if [ "$1" = -uw ] && [ "$FAIL_MOUNT" = 1 ]; then exit 1; fi
if [ "$1" = -ur ] && [ "$FAIL_REMOUNT" = 1 ] && [ ! -e "$FLAG" ]; then : > "$FLAG"; exit 1; fi
exit 0''','sync':'exit 0','cp':'''if [ -n "$FAIL_COPY" ] && [ "${@: -1}" = "$FAIL_COPY" ]; then exit 1; fi
exec /bin/cp "$@"''','mv':'''if [ "$FAIL_RENAME" = 1 ] && [ ! -e "$FLAG" ]; then : > "$FLAG"; exit 1; fi
/bin/mv "$@" || exit 1
if [ "$FAIL_READBACK" = 1 ] && [ ! -e "$FLAG" ]; then : > "$FLAG"; printf bad > "${@: -1}"; fi'''}
  for n,s in wrappers.items():
   f=b/n; f.write_text('#!/bin/bash\n'+s+'\n'); f.chmod(0o755)
  env=os.environ|{'PATH':str(b)+':'+os.environ['PATH'],'FLAG':str(t/'flag')}
  def run(mode,card=sd,**opts):
   script=(P/(mode+'.sh')).read_text().replace('/mnt/efs-system',str(fs)).replace('/mnt/efs-persist',str(persist)).replace('LIVE=/lsd/images/HMISystemD4/8088.png','LIVE='+str(live/'8088.png')).replace('/tmp/CCNN-P0708-R4.lock',str(t/'lock')).replace('/mnt/sdcard*|/fs/sd*',str(sd)+'|'+str(sd2))
   f=t/'run.sh'; f.write_text(script); ret=subprocess.run(['/bin/sh',str(f),str(card)],env=env|opts,stdout=subprocess.PIPE,stderr=subprocess.PIPE,timeout=10)
   assert untouched.read_bytes()==JXE
   return ret.returncode
  def orig(): assert j.read_bytes()==ORIG
  def new(): assert j.read_bytes()==NEW
  def install(): assert run('install')==0; new(); assert (I/'8088.png').read_bytes()==ORIG and (B/'8088.png').read_bytes()==ORIG
  def restore(card=sd2): assert run('restore',card)==0; orig()
  if case=='install': install()
  elif case=='repeat': install(); install()
  elif case=='restore_internal': install(); restore()
  elif case=='restore_sd': install(); shutil.rmtree(I); shutil.copytree(B,B2); restore()
  elif case=='restore_already': install(); restore(); restore()
  elif case=='backup_sd_fail': assert run('install',FAIL_COPY=str(B/'8088.png'))!=0; orig()
  elif case=='backup_internal_fail': assert run('install',FAIL_COPY=str(I/'8088.png'))!=0; orig()
  elif case=='stage_fail': assert run('install',FAIL_COPY=str(stage))!=0; orig()
  elif case=='rename_fail': assert run('install',FAIL_RENAME='1')!=0; orig()
  elif case=='readback_fail': assert run('install',FAIL_READBACK='1')!=0; orig()
  elif case=='mount_fail': assert run('install',FAIL_MOUNT='1')!=0; orig()
  elif case=='remount_fail': assert run('install',FAIL_REMOUNT='1')!=0; orig()
  elif case=='missing_image': j.unlink(); assert run('install')!=0 and not j.exists()
  elif case=='missing_payload': (sd/'skin/8088.png').unlink(); assert run('install')!=0; orig()
  elif case=='conflicting_backups': install(); shutil.copytree(B,B2); (B2/'8088.png').write_bytes(b'other'); assert run('restore',sd2)!=0; new()
  elif case=='restore_stale_stage': install(); stage.write_bytes(b'partial'); restore(); assert not stage.exists()
  elif case=='restore_missing_target': install(); j.unlink(); stage.write_bytes(b'partial'); restore(); assert not stage.exists()
  elif case=='restore_stage_original': install(); restore(); stage.write_bytes(b'partial'); restore(); assert not stage.exists()
  elif case=='restore_no_backup': assert run('restore',sd2)!=0; orig()
  elif case=='restore_fail_retry': install(); assert run('restore',sd2,FAIL_RENAME='1')!=0; new(); restore()
  return {'case':case,'result':'PASS'}
def safe(case):
 try: return check(case)
 except Exception as e: return {'case':case,'result':'FAIL','error':repr(e)}
if __name__=='__main__':
 with ThreadPoolExecutor(max_workers=20) as ex: out=list(ex.map(safe,CASES))
 result={'environment':'Linux /bin/sh, mocked QNX mount/sync and I/O failures; not real QNX','workers':20,'tests':out}
 (P/'results.json').write_text(json.dumps(result,indent=2)); print(json.dumps(result,indent=2)); sys.exit(any(x['result']=='FAIL' for x in out))
