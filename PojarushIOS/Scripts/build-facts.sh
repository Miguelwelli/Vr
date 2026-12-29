#!/usr/bin/env bash
# Generates horizon-facts-26.4.1.zip: the computed tables horizon-prepare
# needs to assemble a player's resources without Java on the device
# (upstream docs/prepare-without-java.md). Runs on a Linux or macOS CI
# runner with a JDK 25: downloads the pinned Mojang files, runs
# `horizon-prepare --prepare --complete`, then `pack-facts`.
#
# Inputs (env):
#   POJARUSH_HORIZON_REPO  sparse clone of WandersTest3/Pojarush_Test3
#   POJARUSH_FACTS_OUT     output zip path (default: ./horizon-facts-26.4.1.zip)
#   POJARUSH_FACTS_WORK    scratch dir (default: ./build/facts-work)
#
# The pinned version/shas come from horizon/research-lock.json of that
# clone, so the archive always matches the engine the app was built with.
set -euo pipefail
trap 'echo "::error::build-facts failed at line $LINENO (exit $?) near: $BASH_COMMAND"' ERR

# sha1sum/sha256sum on Linux; shasum on macOS. Exported for the xargs workers.
if ! command -v sha1sum >/dev/null 2>&1; then sha1sum() { shasum -a 1 "$@"; }; fi
if ! command -v sha256sum >/dev/null 2>&1; then sha256sum() { shasum -a 256 "$@"; }; fi
export -f sha1sum sha256sum 2>/dev/null || true

HERE="$(cd "$(dirname "$0")" && pwd)"
IOS_ROOT="$(cd "$HERE/.." && pwd)"
REPO="${POJARUSH_HORIZON_REPO:?set POJARUSH_HORIZON_REPO to a sparse clone of WandersTest3/Pojarush_Test3}"
WORK="${POJARUSH_FACTS_WORK:-$IOS_ROOT/build/facts-work}"
OUT="${POJARUSH_FACTS_OUT:-$PWD/horizon-facts-26.4.1.zip}"
VERSION="26.4.1"

command -v cargo >/dev/null 2>&1 || { echo "cargo not found" >&2; exit 1; }
command -v python3 >/dev/null 2>&1 || { echo "python3 not found" >&2; exit 1; }

LOCK="$REPO/horizon/research-lock.json"
test -f "$LOCK" || { echo "research-lock.json not found at $LOCK" >&2; exit 1; }
read_lock() { python3 -c "import json,sys; d=json.load(open('$LOCK')); print(d['minecraft'][sys.argv[1]])" "$1"; }
MANIFEST_SHA1="$(read_lock manifest_sha1)"
CLIENT_SHA1="$(read_lock client_sha1)"
SERVER_SHA1="$(read_lock server_sha1)"
JAVA_MAJOR="$(read_lock java_major)"
echo "Pinned Minecraft $VERSION: manifest $MANIFEST_SHA1, Java $JAVA_MAJOR"

# --- JDK of the pinned major (Temurin) -------------------------------------
java_major_now() {
    java -version 2>&1 | head -1 | sed -E 's/.*version "([0-9]+).*/\1/'
}
if ! command -v java >/dev/null 2>&1 || [ "$(java_major_now)" != "$JAVA_MAJOR" ]; then
    echo "== Downloading Temurin JDK $JAVA_MAJOR =="
    mkdir -p "$WORK/jdk"
    ARCH=arm64; [ "$(uname -m)" = "x86_64" ] && ARCH=x64
    case "$(uname -s)" in
        Linux) JDK_OS=linux ;;
        Darwin) JDK_OS=mac ;;
        *) echo "unsupported OS $(uname -s)" >&2; exit 1 ;;
    esac
    curl -sfL --retry 5 --retry-all-errors --retry-delay 5 "https://api.adoptium.net/v3/binary/latest/$JAVA_MAJOR/ga/$JDK_OS/$ARCH/jdk/hotspot/normal/eclipse" \
        -o "$WORK/jdk.tar.gz"
    tar -xzf "$WORK/jdk.tar.gz" -C "$WORK/jdk" --strip-components=1
    export JAVA_HOME="$WORK/jdk"
elif [ -z "${JAVA_HOME:-}" ] && [ "$(uname -s)" = "Darwin" ] && [ -x /usr/libexec/java_home ]; then
    export JAVA_HOME="$(/usr/libexec/java_home -v "$JAVA_MAJOR" 2>/dev/null || true)"
fi
export PATH="$JAVA_HOME/bin:$PATH"
echo "Java: $(java -version 2>&1 | head -1) (JAVA_HOME=$JAVA_HOME)"

# --- Download helpers -------------------------------------------------------
fetch() {
    # $1 url, $2 dest, $3 sha1
    mkdir -p "$(dirname "$2")"
    if [ -f "$2" ] && [ "$(sha1sum "$2" | awk '{print $1}')" = "$3" ]; then
        return 0
    fi
    curl -sfL --retry 5 --retry-all-errors --retry-delay 5 "$1" -o "$2.tmp" || { echo "::error::download failed: $1"; exit 1; }
    got="$(sha1sum "$2.tmp" | awk '{print $1}')"
    [ "$got" = "$3" ] || { echo "sha1 mismatch for $1: $got != $3" >&2; exit 1; }
    mv "$2.tmp" "$2"
}

MC="$WORK/minecraft"
VD="$MC/versions/$VERSION"
mkdir -p "$VD" "$MC/assets/indexes" "$MC/assets/objects" "$WORK/prepare-root"

echo "== Version JSON + jars =="
fetch "https://piston-meta.mojang.com/v1/packages/$MANIFEST_SHA1/$VERSION.json" "$VD/$VERSION.json" "$MANIFEST_SHA1"
python3 - "$VD/$VERSION.json" "$MC" "$CLIENT_SHA1" "$SERVER_SHA1" > "$WORK/fetches.txt" <<'PYEOF'
import json, sys
doc = json.load(open(sys.argv[1]))
mc = sys.argv[2]
dl = doc["downloads"]
print(dl["client"]["url"], sys.argv[3], f"{mc}/versions/{doc['id']}/{doc['id']}.jar")
print(dl["server"]["url"], sys.argv[4], f"{mc}/server-{doc['id']}.jar")
ai = doc["assetIndex"]
print(ai["url"], ai["sha1"], f"{mc}/assets/indexes/{ai['id']}.json")
for lib in doc.get("libraries", []):
    a = (lib.get("downloads") or {}).get("artifact")
    if a:
        print(a["url"], a["sha1"], f"{mc}/libraries/{a['path']}")
PYEOF
while read -r url sha1 dest; do fetch "$url" "$dest" "$sha1"; done < "$WORK/fetches.txt"

echo "== Assets =="
python3 - "$VD/$VERSION.json" "$MC" > "$WORK/assets.txt" <<'PYEOF'
import json, sys, os
doc = json.load(open(sys.argv[1]))
mc = sys.argv[2]
ai = doc["assetIndex"]
index = json.load(open(f"{mc}/assets/indexes/{ai['id']}.json"))
jobs = {}
for name, obj in index["objects"].items():
    h = obj["hash"]
    jobs[h] = (f"https://resources.download.minecraft.net/{h[:2]}/{h}", f"{mc}/assets/objects/{h[:2]}/{h}", h)
for url, dest, h in jobs.values():
    print(url, h, dest)
PYEOF
wc -l < "$WORK/assets.txt" | xargs echo "asset objects:"
# Parallel fetch, 8 at a time; each line: url sha1 dest.
if ! cat "$WORK/assets.txt" | xargs -P 8 -n 3 bash -c '
    dest="$3"; dir="$(dirname "$dest")"; mkdir -p "$dir"
    [ -f "$dest" ] && [ "$(sha1sum "$dest" | awk "{print \$1}")" = "$2" ] && exit 0
    curl -sfL --retry 5 --retry-all-errors --retry-delay 5 "$1" -o "$dest.tmp" && mv "$dest.tmp" "$dest"
' _; then
    echo "::error::asset objects download failed"
    exit 1
fi

# --- Prepare + pack ---------------------------------------------------------
echo "== Building horizon-prepare (host) =="
cargo build --release --manifest-path "$REPO/horizon/Cargo.toml" -p horizon-prepare
BIN="$REPO/horizon/target/release/horizon-prepare"
test -x "$BIN" || { echo "horizon-prepare binary not found: $BIN" >&2; exit 1; }

# horizon-prepare reads its pinned inputs from --root (the Android bundle):
# research-lock.json, the exporters folder and the prepare crate sources.
echo "== Staging the prepare root (bundle files) =="
cp "$REPO/horizon/research-lock.json" "$WORK/prepare-root/research-lock.json"
# The compiled exporters bundle only exists in the APK; on a dev machine
# --prepare compiles it from the crate sources with the JDK. Copy if present.
if [ -d "$REPO/horizon/exporters" ]; then
    cp -R "$REPO/horizon/exporters" "$WORK/prepare-root/exporters"
fi
mkdir -p "$WORK/prepare-root/crates"
cp -R "$REPO/horizon/crates/horizon-prepare" "$WORK/prepare-root/crates/horizon-prepare"

# The parity exporter sources (mods/horizon/src/test/java/dev/horizonlab/
# parity/*.java) are NOT in git: they ship only inside the official Android
# APK's assets/horizon bundle (Pojarush/build.gradle.kts verifyPrepareBundle).
# horizon-prepare needs them under --root to hash (exporter_sha256) and to
# compile the exporters. Stage them from the release APK whose bundle
# research-lock.json matches the pinned repo lock; fail loudly otherwise.
echo "== Staging parity exporter sources from the official APK bundle =="
stage_apk_bundle() {
    local url="$1" tag="$2"
    local apk="$WORK/pojarush-$tag.apk" dir="$WORK/apk-$tag"
    echo "downloading $url"
    curl -sfL --retry 5 --retry-all-errors --retry-delay 5 "$url" -o "$apk" || return 1
    mkdir -p "$dir"
    unzip -q -o "$apk" -d "$dir" || return 1
    local bundle="$dir/assets/horizon"
    [ -f "$bundle/mods/horizon/src/test/java/dev/horizonlab/parity/VanillaHeightmapOracle.java" ] || return 1
    cmp -s "$bundle/research-lock.json" "$REPO/horizon/research-lock.json" || return 1
    cp -R "$bundle/mods" "$WORK/prepare-root/mods" || return 1
    # Precompiled exporter classes: reused when their key matches the staged
    # sources; harmless when prepare recompiles instead.
    if [ -f "$bundle/exporters/manifest.json" ]; then
        cp -R "$bundle/exporters" "$WORK/prepare-root/exporters" || return 1
    fi
    echo "bundle staged from Pojarush $tag"
}
if ! stage_apk_bundle "https://github.com/WandersTest3/pojarush_test3/releases/download/Pojarush-V3.0.6/Pojarush-3.0.6-arm64-v8a.apk" "3.0.6" \
    && ! stage_apk_bundle "https://github.com/WandersTest3/pojarush_test3/releases/download/Pojarush-V4.0.0/Pojarush.4.0.0.arm64-v8.apk" "4.0.0"; then
    echo "::error::no official APK bundle matches the pinned research-lock.json (tried 3.0.6, 4.0.0); bump the pin or the APK list together"
    exit 1
fi
test -f "$WORK/prepare-root/mods/horizon/src/test/java/dev/horizonlab/parity/VanillaHeightmapOracle.java" \
    || { echo "::error::parity exporter sources missing from prepare root"; exit 1; }

echo "== horizon-prepare --prepare --complete =="
if ! "$BIN" --prepare --complete \
    --root "$WORK/prepare-root" \
    --minecraft-dir "$MC" \
    --server-jar "$MC/server-$VERSION.jar" > "$WORK/prepare.log" 2>&1; then
    tail -30 "$WORK/prepare.log" | while IFS= read -r line; do echo "::error::prepare: ${line}"; done
    exit 1
fi
tail -5 "$WORK/prepare.log"

RESOURCES="$WORK/prepare-root/.local/horizon-client/$VERSION"
test -f "$RESOURCES/horizon-resources.json" || { echo "preparation produced no horizon-resources.json" >&2; exit 1; }

echo "== pack-facts =="
"$BIN" pack-facts --resources "$RESOURCES" --out "$OUT"
# --check needs --root for its research-lock.json (it otherwise searches
# up from the cwd and exits 2 without finding the pin).
if ! "$BIN" --check --root "$WORK/prepare-root" --output "$RESOURCES" > "$WORK/check.log" 2>&1; then
    cat "$WORK/check.log" | while IFS= read -r line; do echo "::error::check: ${line}"; done
    exit 1
fi

echo "facts archive: $OUT"
sha256sum "$OUT" | tee "$OUT.sha256"
ls -lh "$OUT"
