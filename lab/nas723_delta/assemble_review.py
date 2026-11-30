"""NAS 3.723 additive host assembly for review only.
No vehicle writes, no SWDL output; never modify old music template in place.
R09 build.json must come from the verified retained stage2 artifact.
"""
import hashlib
import io
import zipfile
import struct

MUSIC = "de/audi/tghu/media/hmi/mibhigh3d/MediaScreenBag4.class"
ROTATION = "de/audi/tghu/hmi/view/MusicSkinRotation.class"
HELPER = "de/audi/tghu/hmi/view/NasBackground723.class"
TARGETS = {
    "02": ("HMIMediaMIBHigh3D", 29001, (
        "de/audi/tghu/system/hmi/mibhigh3d/SystemScreenBag1",)),
    "05": ("HMIMediaMIBHigh3D", 29002, (
        "de/audi/tghu/tuner/hmi/mibhigh3d/TunerScreenBag1",
        "de/audi/tghu/tuner/hmi/mibhigh3d/TunerScreenBag3")),
    "08": ("HMIMediaMIBHigh3D", 29003, (
        "de/audi/tghu/car/hmi/mibhigh3d/CarScreenBag1",
        "de/audi/tghu/car/hmi/mibhigh3d/CarScreenBag6")),
}
BASE_SHA = "7a13f927541244db245d2505b95efd594dccc13a8135d234d94b2204e1633f64"
ROT_SHA = "0c5dc4c239cda7a1e66413c19316dabf7736b00bbb67edc6743916f8caa7bba7"

def digest(data):
    return hashlib.sha256(data).hexdigest()

def require(ok, message):
    if not ok:
        raise ValueError(message)

def read_classes(raw, expected):
    require(isinstance(raw, bytes) and len(raw) <= 512 * 1024, "jar size")
    with zipfile.ZipFile(io.BytesIO(raw)) as z:
        entries = z.infolist()
        require(len(entries) == len(expected) and {i.filename for i in entries} == set(expected), "jar inventory")
        result = {}
        for entry in entries:
            require(8 <= entry.file_size <= 512 * 1024, "class size")
            b = z.read(entry)
            require(b[:4] == bytes.fromhex("cafebabe") and b[6:8] == bytes.fromhex("002e"), "class format")
            result[entry.filename] = b
    return result

INTERVALS = (180, 900, 3600, 86400, 604800, 2592000, 60)
def configure_music(base, rotation, count, seconds):
    """Match the exact NAS 3.722 batch_payload.configured_jar algorithm."""
    require(digest(base) == BASE_SHA and digest(rotation) == ROT_SHA, "old template fingerprint")
    require(type(count) is int and 1 <= count <= 5 and type(seconds) is int and seconds in INTERVALS, "rotation configuration")
    if count == 1:
        return read_classes(base, [MUSIC])
    old = read_classes(rotation, [MUSIC, ROTATION])
    anchor = bytes.fromhex("110003110004b7042c")
    b = old[MUSIC]
    require(b.count(anchor) == 1 and b.find(anchor) == 81647, "old rotation instruction anchor")
    new = bytes([0x11])+struct.pack(">H",count)+bytes([0x11])+struct.pack(">H",INTERVALS.index(seconds)+1)+anchor[6:]
    old[MUSIC] = b.replace(anchor,new,1)
    return old

def assemble_review(music, candidates, evidence, *, rotation=None, count=1, seconds=86400):
    """Exact original music template plus only selected verified candidate classes.
    This is not an installable archive, and is not a renderer/runtime test.
    """
    if rotation is not None:
        old = configure_music(music, rotation, count, seconds)
    else:
        h = digest(music)
        require(h in (BASE_SHA, ROT_SHA), "unknown music template")
        require(count == 1 and seconds == 86400, "configured rotation needs both exact templates")
        old = read_classes(music, [MUSIC] if h == BASE_SHA else [MUSIC, ROTATION])
    require(candidates and set(candidates) <= set(TARGETS), "unknown feature")
    rows = evidence["candidates"]
    checks = {r["feature"]: r for r in evidence["checks"]}
    merged = dict(old)
    destinations = {}
    for feature in sorted(candidates):
        directory, number, names = TARGETS[feature]
        expected = {r["class"]: r for r in rows if r["feature"] == feature}
        require(set(expected) == set(names), "evidence class inventory")
        check = checks[feature]
        require(check["abi_exit"] == 0, "ABI not verified")
        classes = read_classes(candidates[feature], [n+".class" for n in names] + [HELPER])
        require(digest(classes[HELPER]) == check["helper_sha256"], "helper fingerprint")
        for name in names:
            row = expected[name]
            require(row["trial_bitmap"] == number, "trial bitmap mismatch")
            require(digest(classes[name+".class"]) == row["sha256"], "candidate fingerprint")
        for name,b in classes.items():
            require(name not in merged or merged[name] == b, "class collision")
            merged[name] = b
        require(number // 10000 == 28999 // 10000, "must use vehicle-proven bundle index 2")
        destinations[feature] = "/eso/hmi/lsd/images/%s/%d.png" % (directory, number)
    require(all(merged[k] == v for k,v in old.items()), "music changed")
    out = io.BytesIO()
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        for name,b in sorted(merged.items()):
            i = zipfile.ZipInfo(name)
            i.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(i,b)
    result = out.getvalue()
    require(len(result) <= 128 * 1024, "exceeds exact old installer JAR size limit")
    require(read_classes(result, merged) == merged, "roundtrip")
    return result, {"image_destinations": destinations, "music_preserved": True,
        "jar_bytes": len(result), "registry_bundle_index_verified_static": True, "resource_loader_runtime_proven": False,
        "install_authorized": False}
