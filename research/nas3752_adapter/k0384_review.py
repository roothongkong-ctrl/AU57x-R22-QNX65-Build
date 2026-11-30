"""Unregistered NAS v3.752 K0384 review adapter. No SWDL files or vehicle writes."""
import hashlib, io, json, zipfile
from PIL import Image
from .audi_skin import normalize_png

TRAIN = 'HN+_CN_AU3G_K0384'
STOCK = 'aee761ec18c05a5410cd1dfa420bccb46db8a8f6c6753add02a9b148c4d5864b'
PATCH = 'd36efc2fbead7517b331d3e69e78105492faaf52515774b2edfdaf34a6bfcb1f'
PIN = {'mh':'1061434b4ec2aca9427da03b242f492751e0a331a133d40b508fae30581ae06b', 'hf':'1d835e596e8810a9ec1d78d86380caab4b4d742a9923459607680dda4c3f442e'}
BLOCKS = {f'blocks/{n}.bin' for n in (0,1985,1994,2023,2025,3323)}

def sha(b): return hashlib.sha256(b).hexdigest()

def template(blob, mode):
    if mode not in PIN or sha(blob)!=PIN[mode]: raise ValueError('K0384 review template mismatch')
    with zipfile.ZipFile(io.BytesIO(blob)) as z:
        files={n:z.read(n) for n in z.namelist()}
    m=json.loads(files.pop('manifest.json'))
    required=BLOCKS|({'image.png'} if mode=='mh' else set())
    a,b=(STOCK,PATCH) if mode=='mh' else (PATCH,STOCK)
    expected={'train':TRAIN,'action':mode,'lab_only':True,'release_allowed':False,'input':a,'output':b,'files':{n:sha(v) for n,v in files.items()}}
    if set(files)!=required or m!=expected:raise ValueError('K0384 review manifest mismatch')
    return m,files

def build_review(images, seconds, *, firmware, add_template, restore_template):
    """Fixed music background only; returns host-only pair, never allocates a SWDL version."""
    if firmware!=TRAIN: raise ValueError('wrong firmware')
    if len(images)!=1 or seconds!=86400: raise ValueError('K0384 review supports a fixed image only')
    m,files=template(add_template,'mh');template(restore_template,'hf')
    with Image.open(io.BytesIO(normalize_png(images[0]))) as im:
        out=io.BytesIO(); im.convert('RGB').save(out,format='PNG',compress_level=6)
    image=out.getvalue()
    if len(image)>2_000_000:raise ValueError('image too large')
    files['image.png']=image;m['files']['image.png']=sha(image)
    result=io.BytesIO()
    with zipfile.ZipFile(result,'w',zipfile.ZIP_DEFLATED) as z:
        for n,v in sorted({'manifest.json':json.dumps(m,sort_keys=True).encode(),**files}.items()):
            zi=zipfile.ZipInfo(n);zi.compress_type=zipfile.ZIP_DEFLATED;z.writestr(zi,v)
    return result.getvalue(),restore_template
