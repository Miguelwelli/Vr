#!/usr/bin/env python3
"""
Liquid TV Launcher — offline APK builder.

Pipeline (no Android SDK / Gradle / network needed):
  javac (ECJ jar) -> class files -> dx -> classes.dex
  hand-encoded binary AndroidManifest.xml (ResXMLTree)
  aligned ZIP -> apksigner (v1 + v2)

Tools are expected in /tmp (see README in the repo root for how they were
obtained in the sandbox) or in ./buildtools next to this script.
"""
import json
import os
import struct
import subprocess
import sys
import zipfile
import zlib

ROOT = os.path.dirname(os.path.abspath(__file__))          # liquidtv/
REPO = os.path.dirname(ROOT)                                 # repo root
BUILD = os.path.join(REPO, "build")
OUT_APK = os.path.join(REPO, "LiquidTV.apk")
UNSIGNED = os.path.join(BUILD, "unsigned.apk")

JAVA_HOME = "/usr/local/lib/python3.11/dist-packages/jdk4py/java-runtime"
JAVA = os.environ.get("JAVA_BIN", os.path.join(JAVA_HOME, "bin", "java"))
KEYTOOL = os.path.join(JAVA_HOME, "bin", "keytool")
KEYSTORE = "/tmp/liquidtv.keystore"
KS_PASS = "liquidtv123"
KS_ALIAS = "liquidtv"


def find_tool(candidates, env_name):
    v = os.environ.get(env_name)
    if v and os.path.exists(v):
        return v
    for c in candidates:
        if os.path.exists(c):
            return c
    raise FileNotFoundError("tool not found: %s (set %s)" % (candidates[0], env_name))


ECJ = find_tool([
    "/tmp/Compilador-de-Java-para-DEX-main/app/biblis/ecj-4.8.jar",
    os.path.join(ROOT, "buildtools", "ecj-4.8.jar")], "ECJ_JAR")
DX = find_tool([
    "/tmp/decompile/DecompileApk-master/app/runLibs/dex-tools-2.1-SNAPSHOT/lib/dx-23.0.0.jar"], "DX_JAR")
APKSIGNER = find_tool([
    "/tmp/decompile/DecompileApk-master/app/runLibs/apksigner_xyc000.jar"], "APKSIGNER_JAR")
ANDROID_JAR = find_tool([
    "/tmp/aosp-android-jar-main/android-28/android.jar"], "ANDROID_JAR")

RATTR = os.path.join(REPO, "buildtools", "rattr.json")
PKG = "br.com.miguel.liquidtv"
ANDROID_NS = "http://schemas.android.com/apk/res/android"


def run(cmd, **kw):
    print("+", " ".join(cmd))
    subprocess.run(cmd, check=True, **kw)


# --------------------------------------------------------------------------
# 1) Java -> dex
# --------------------------------------------------------------------------
def compile_java():
    import glob
    srcs = sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.java"), recursive=True))
    classes_dir = os.path.join(BUILD, "classes")
    subprocess.run(["rm", "-rf", classes_dir])
    os.makedirs(classes_dir, exist_ok=True)
    run([JAVA, "-jar", ECJ, "-1.7", "-cp", ANDROID_JAR, "-d", classes_dir] + srcs)
    dex_path = os.path.join(BUILD, "classes.dex")
    run([JAVA, "-jar", DX, "--dex", "--output=" + dex_path, classes_dir])
    return dex_path


# --------------------------------------------------------------------------
# 2) Binary AndroidManifest.xml (ResXMLTree chunks)
# --------------------------------------------------------------------------
T_STRING_POOL = 0x0001
T_XML = 0x0003
T_RESOURCE_MAP = 0x0180
T_START_NS = 0x0100
T_END_NS = 0x0101
T_START_EL = 0x0102
T_END_EL = 0x0103

DT_REFERENCE = 0x01
DT_STRING = 0x03
DT_INT_DEC = 0x10
DT_BOOLEAN = 0x12
NO_NS = 0xFFFFFFFF


class Pool:
    def __init__(self):
        self.strings = []
        self.index = {}

    def idx(self, s):
        if s not in self.index:
            self.index[s] = len(self.strings)
            self.strings.append(s)
        return self.index[s]

    @staticmethod
    def _u16len(n):
        if n < 0x8000:
            return struct.pack("<H", n)
        return struct.pack("<HH", 0x8000 | (n >> 16), n & 0xFFFF)

    def build(self):
        # UTF-16LE pool (flags=0): uint16 len + utf16le + uint16 NUL.
        # No per-string padding (matches aapt); chunk padded to 4 at end.
        encoded = []
        for s in self.strings:
            b = s.encode("utf-16-le")
            units = len(b) // 2
            encoded.append(self._u16len(units) + b + b"\x00\x00")
        offsets = []
        off = 0
        for e in encoded:
            offsets.append(off)
            off += len(e)
        header_size = 28
        strings_start = header_size + 4 * len(self.strings)
        size = strings_start + off
        size += (-size) % 4
        out = struct.pack("<HHI", T_STRING_POOL, header_size, size)
        out += struct.pack("<IIIII", len(self.strings), 0, 0, strings_start, 0)
        for o in offsets:
            out += struct.pack("<I", o)
        for e in encoded:
            out += e
        out += b"\x00" * (size - len(out))
        return out


def typed_value(pool, tv):
    # tv = ("s", str) | ("i", int) | ("b", bool) | ("r", resid)
    kind, val = tv
    if kind == "s":
        return DT_STRING, pool.idx(val), pool.idx(val)
    if kind == "i":
        return DT_INT_DEC, val & 0xFFFFFFFF, NO_NS
    if kind == "b":
        return DT_BOOLEAN, (1 if val else 0), NO_NS
    if kind == "r":
        return DT_REFERENCE, val & 0xFFFFFFFF, NO_NS
    raise ValueError(kind)


def chunk_header(typ, header_size, size):
    return struct.pack("<HHI", typ, header_size, size)


def node_chunk(typ, extra8):
    """End-element / namespace chunks: headerSize=16, total size=24."""
    return (chunk_header(typ, 16, 24) + struct.pack("<II", 0, NO_NS) + extra8)


def start_element_chunk(name_i, attrs_bytes, attr_count):
    """Start-element chunk: headerSize=16 (node only), then 20-byte attrExt.

    NOTE: idIndex must be the attribute count (aapt writes it that way when
    there is no android:id attribute). The apksig parser derives the
    attributes end offset from idIndex, so 0xFFFF ('none') breaks signing:
    endOffset = 20 + 65535*20 = 1310720 > chunk size.
    """
    total = 16 + 20 + len(attrs_bytes)
    attr_ext = struct.pack("<IIHHHHH", NO_NS, name_i, 20, 20, attr_count, 0, 0) + b"\x00\x00"
    return (chunk_header(T_START_EL, 16, total)
            + struct.pack("<II", 0, NO_NS) + attr_ext + attrs_bytes)


def build_manifest():
    with open(RATTR) as f:
        attr_ids = json.load(f)["attr"]
    pool = Pool()
    ns_idx = pool.idx(ANDROID_NS)
    prefix_idx = pool.idx("android")

    # element tree: (name, [(ns_or_None, attr_name, typed)], [children])
    def S(v): return ("s", v)
    def I(v): return ("i", v)
    def B(v): return ("b", v)
    def R(v): return ("r", v)
    A = ANDROID_NS
    THEME_FULLSCREEN = 0x0103012A  # Theme.DeviceDefault.NoActionBar.Fullscreen

    tree = (
        "manifest",
        [(None, "package", S(PKG)),
         (A, "versionCode", I(1)),
         (A, "versionName", S("1.0"))],
        [
            ("uses-sdk", [(A, "minSdkVersion", I(21)),
                          (A, "targetSdkVersion", I(28))], []),
            ("uses-permission",
             [(A, "name", S("android.permission.ACCESS_WIFI_STATE"))], []),
            ("uses-permission",
             [(A, "name", S("android.permission.BLUETOOTH"))], []),
            ("application",
             [(A, "label", S("Liquid TV")),
              (A, "theme", R(THEME_FULLSCREEN)),
              (A, "isGame", B(True)),
              (A, "resizeableActivity", B(True))],
             [
                 ("activity",
                  [(A, "name", S(PKG + ".MainActivity")),
                   (A, "label", S("Liquid TV")),
                   (A, "launchMode", I(2)),  # singleTask
                   (A, "clearTaskOnLaunch", B(True)),
                   (A, "stateNotNeeded", B(True)),
                   (A, "resizeableActivity", B(True))],
                  [("intent-filter", [], [
                      ("action", [(A, "name", S("android.intent.action.MAIN"))], []),
                      ("category", [(A, "name", S("android.intent.category.HOME"))], []),
                      ("category", [(A, "name", S("android.intent.category.DEFAULT"))], []),
                      ("category", [(A, "name", S("android.intent.category.LAUNCHER"))], []),
                      ("category", [(A, "name", S("android.intent.category.LEANBACK_LAUNCHER"))], []),
                  ])]),
                 ("service",
                  [(A, "name", S(PKG + ".NotifListener")),
                   (A, "label", S("Liquid TV Media")),
                   (A, "permission", S("android.permission.BIND_NOTIFICATION_LISTENER_SERVICE")),
                   (A, "exported", B(True))],
                  [("intent-filter", [], [
                      ("action", [(A, "name", S("android.service.notification.NotificationListenerService"))], []),
                  ])]),
             ]),
        ],
    )

    # pass 1: collect strings (deterministic order)
    def collect(el):
        name, attrs, children = el
        pool.idx(name)
        for (ns, aname, tv) in attrs:
            if ns == A:
                pool.idx(aname)
            else:
                pool.idx(aname)
            if tv[0] == "s":
                pool.idx(tv[1])
        for ch in children:
            collect(ch)
    collect(tree)

    # resource map: stringIndex -> android attr id
    res_map = [0] * len(pool.strings)
    for s, i in pool.index.items():
        if s in attr_ids and s in (
                "versionCode", "versionName", "minSdkVersion", "targetSdkVersion",
                "label", "theme", "isGame", "resizeableActivity", "name",
                "launchMode", "clearTaskOnLaunch", "stateNotNeeded",
                "permission", "exported"):
            res_map[i] = attr_ids[s]

    def emit(el):
        name, attrs, children = el
        name_i = pool.idx(name)
        attr_bytes = b""
        for (ns, aname, tv) in attrs:
            dt, data, raw = typed_value(pool, tv)
            attr_ns = ns_idx if ns == A else NO_NS
            attr_bytes += struct.pack("<IIIHBBI", attr_ns, pool.idx(aname),
                                      raw, 8, 0, dt, data)
        out = start_element_chunk(name_i, attr_bytes, len(attrs))
        for ch in children:
            out += emit(ch)
        out += node_chunk(T_END_EL, struct.pack("<II", NO_NS, name_i))
        return out

    body = b""
    body += pool.build()
    # resource map chunk
    rm_payload = b"".join(struct.pack("<I", v) for v in res_map)
    body += chunk_header(T_RESOURCE_MAP, 8, 8 + len(rm_payload)) + rm_payload
    # start/end namespace
    body += node_chunk(T_START_NS, struct.pack("<II", prefix_idx, ns_idx))
    body += emit(tree)
    body += node_chunk(T_END_NS, struct.pack("<II", prefix_idx, ns_idx))

    total = 8 + len(body)
    return chunk_header(T_XML, 8, total) + body


def validate_manifest(data):
    try:
        from androguard.core.axml import AXMLPrinter
        xml = AXMLPrinter(data).get_xml().decode("utf-8", "replace")
        print("---- decoded AndroidManifest.xml ----")
        print(xml[:3000])
        print("-------------------------------------")
        return True
    except Exception as e:
        print("WARNING: androguard could not parse manifest:", e)
        return False


# --------------------------------------------------------------------------
# 3) Aligned ZIP writer (stored, 4-byte aligned data)
# --------------------------------------------------------------------------
def write_aligned_zip(path, entries):
    out = bytearray()
    centrals = []
    dos_time = 0
    dos_date = ((2024 - 1980) << 9) | (1 << 5) | 1
    for name, data in entries:
        name_b = name.encode("utf-8")
        crc = zlib.crc32(data) & 0xFFFFFFFF
        local_offset = len(out)
        # compute alignment padding
        base = local_offset + 30 + len(name_b)
        pad = (-base) % 4
        if pad == 0:
            extra = b""
        else:
            elen = pad if pad >= 4 else pad + 4
            extra = struct.pack("<HH", 0xD935, elen - 4) + b"\x00" * (elen - 4)
        out += struct.pack("<IHHHHHIIIHH", 0x04034B50, 20, 0, 0, dos_time, dos_date,
                           crc, len(data), len(data), len(name_b), len(extra))
        out += name_b + extra + data
        centrals.append((name_b, crc, len(data), local_offset))
    cd_start = len(out)
    for name_b, crc, size, local_offset in centrals:
        out += struct.pack("<IHHHHHHIIIHHHHHII", 0x02014B50, 20, 20, 0, 0,
                           dos_time, dos_date, crc, size, size,
                           len(name_b), 0, 0, 0, 0, 0, local_offset)
        out += name_b
    cd_size = len(out) - cd_start
    out += struct.pack("<IHHHHIIH", 0x06054B50, 0, 0, len(centrals), len(centrals),
                       cd_size, cd_start, 0)
    with open(path, "wb") as f:
        f.write(bytes(out))


# --------------------------------------------------------------------------
# 4) Sign
# --------------------------------------------------------------------------
def ensure_keystore():
    if not os.path.exists(KEYSTORE):
        run([KEYTOOL, "-genkeypair", "-keystore", KEYSTORE, "-alias", KS_ALIAS,
             "-keyalg", "RSA", "-keysize", "2048", "-validity", "10000",
             "-storepass", KS_PASS, "-keypass", KS_PASS,
             "-dname", "CN=Liquid TV, O=Miguel, C=BR"])


def sign_apk():
    ensure_keystore()
    run([JAVA, "-jar", APKSIGNER, "sign",
         "--ks", KEYSTORE, "--ks-pass", "pass:" + KS_PASS,
         "--key-pass", "pass:" + KS_PASS, "--ks-key-alias", KS_ALIAS,
         "--v1-signing-enabled", "true", "--v2-signing-enabled", "true",
         "--out", OUT_APK, UNSIGNED])
    run([JAVA, "-jar", APKSIGNER, "verify", "--verbose", OUT_APK])


def main():
    os.makedirs(BUILD, exist_ok=True)
    if "--skip-java" not in sys.argv:
        dex_path = compile_java()
    else:
        dex_path = os.path.join(BUILD, "classes.dex")

    manifest = build_manifest()
    validate_manifest(manifest)

    entries = [("AndroidManifest.xml", manifest)]
    with open(dex_path, "rb") as f:
        entries.append(("classes.dex", f.read()))
    assets_dir = os.path.join(ROOT, "assets")
    for fn in sorted(os.listdir(assets_dir)):
        if fn.endswith(".jpg"):
            with open(os.path.join(assets_dir, fn), "rb") as f:
                entries.append(("assets/" + fn, f.read()))

    write_aligned_zip(UNSIGNED, entries)
    print("unsigned apk:", UNSIGNED, os.path.getsize(UNSIGNED), "bytes")

    sign_apk()
    print("signed apk:", OUT_APK, os.path.getsize(OUT_APK), "bytes")

    # androguard sanity check
    try:
        from androguard.core.apk import APK
        a = APK(OUT_APK)
        print("package:", a.get_package())
        print("activities:", a.get_activities())
        print("permissions:", a.get_permissions())
        print("min/target sdk:", a.get_min_sdk_version(), a.get_target_sdk_version())
    except Exception as e:
        print("androguard check failed:", e)


if __name__ == "__main__":
    main()
