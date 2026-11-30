"""NAS 3.723 additive host assembly for review only.
No vehicle writes, no SWDL output; never modify old music template in place.
R09 build.json must come from the verified retained stage2 artifact.
"""
import hashlib
import io
import zipfile

MUSIC = "de/audi/tghu/media/hmi/mibhigh3d/MediaScreenBag4.class"
ROTATION = "de/audi/tghu/hmi/view/MusicSkinRotation.class"
HELPER = "de/audi/tghu/hmi/view/NasBackground723.class"
TARGETS = {
    "02": ("HMISystemMIBHigh3D", 29001, (
        "de/audi/tghu/system/hmi/mibhigh3d/SystemScreenBag1",)),
    "05": ("HMITunerMIBHigh3D", 29002, (
        "de/audi/tghu/tuner/hmi/mibhigh3d/TunerScreenBag1",
        "de/audi/tghu/tuner/hmi/mibhigh3d/TunerScreenBag3")),
    "08": ("HMICarMIBHigh3D", 29003, (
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
            require(b[:4] == bytes.fromhex("cafebabe") and b[6:8] == b"\\x00\\x2e", "class format")
            result[entry.filename] = b
    return result

def assemble_review(music, candidates, evidence):
    """Exact original music template plus only selected verified candidate classes.
    This is not an installable archive, and is not a renderer/runtime test.
    """
    h = digest(music)
    require(h in (BASE_SHA, ROT_SHA), "unknown music template")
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
        destinations[feature] = "/eso/hmi/lsd/images/%s/%d.png" % (directory, number)
    require(all(merged[k] == v for k,v in old.items()), "music changed")
    out = io.BytesIO()
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        for name,b in sorted(merged.items()):
            i = zipfile.ZipInfo(name)
            i.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(i,b)
    result = out.getvalue()
    require(read_classes(result, merged) == merged, "roundtrip")
    return result, {"image_destinations": destinations, "music_preserved": True,
        "jar_bytes": len(result), "resource_loader_runtime_proven": False,
        "install_authorized": False}
