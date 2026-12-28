#!/usr/bin/env bash
# Builds the Horizon engine for iOS (arm64, device) as
# Frameworks/PojarushHorizon.xcframework, which the app links.
#
# Two modes:
#   real  POJARUSH_HORIZON_REPO=<sparse clone of WandersTest3/Pojarush_Test3>
#         POJARUSH_WINIT_DIR=<winit v0.30.13 clone>
#         Applies HorizonIOS/patches/*.patch to both trees (idempotently),
#         builds HorizonIOS/bridge against them and packs the static lib.
#   stub  (default when the variables above are not set) builds
#         HorizonIOS/stub: same ABI, no engine. Local launcher-only builds
#         and first Xcode opens keep working; the app reports the engine
#         as not embedded.
#
# Requires: cargo (rustup), xcodebuild.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
IOS_ROOT="$(cd "$HERE/.." && pwd)"
ENGINE_DIR="$IOS_ROOT/HorizonIOS"
TARGET="${POJARUSH_IOS_TARGET:-aarch64-apple-ios}"
OUT="${POJARUSH_HORIZON_OUT:-$IOS_ROOT/Frameworks/PojarushHorizon.xcframework}"
WORK="${POJARUSH_HORIZON_WORK:-$IOS_ROOT/build/horizon-work}"

command -v cargo >/dev/null 2>&1 || { echo "cargo not found: install Rust with https://rustup.rs" >&2; exit 1; }

apply_patch_idempotent() {
    # $1 = repo dir, $2 = patch file
    if git -C "$1" apply --check "$2" 2>/dev/null; then
        git -C "$1" apply "$2"
        echo "patch applied: $(basename "$2")"
    elif git -C "$1" apply --reverse --check "$2" 2>/dev/null; then
        echo "patch already applied: $(basename "$2")"
    else
        echo "::error::patch does not apply (neither direction): $2"
        git -C "$1" apply --check "$2" 2>&1 | head -20 | while IFS= read -r line; do echo "::error::${line}"; done || true
        exit 1
    fi
}

MODE=stub
LIB=""
if [ "${POJARUSH_HORIZON:-}" = "real" ] || { [ -n "${POJARUSH_HORIZON_REPO:-}" ] && [ -n "${POJARUSH_WINIT_DIR:-}" ]; }; then
    MODE=real
fi

rm -rf "$WORK"
mkdir -p "$WORK"

if [ "$MODE" = real ]; then
    echo "== Horizon engine (real): applying iOS patches =="
    apply_patch_idempotent "$POJARUSH_HORIZON_REPO" "$ENGINE_DIR/patches/horizon-client-ios.patch"
    apply_patch_idempotent "$POJARUSH_WINIT_DIR" "$ENGINE_DIR/patches/winit-ios-embed.patch"

    cp -R "$ENGINE_DIR/bridge" "$WORK/horizon-ios-bridge"
    # Seed the upstream lockfile so dependency versions match the tested
    # Android build (the winit patch then swaps that one source to path).
    cp "$POJARUSH_HORIZON_REPO/horizon/Cargo.lock" "$WORK/horizon-ios-bridge/Cargo.lock" 2>/dev/null || true
    ln -s "$POJARUSH_HORIZON_REPO" "$WORK/upstream"
    ln -s "$POJARUSH_WINIT_DIR" "$WORK/winit"

    echo "== Building $TARGET (horizon-ios-bridge) =="
    rustup target add "$TARGET"
    # Persistent target dir (outside $WORK, wiped above) so CI can cache the
    # compiled artifacts between runs; source paths are stable across runs.
    export CARGO_TARGET_DIR="${CARGO_TARGET_DIR:-$IOS_ROOT/build/cargo-target}"
    if ! IPHONEOS_DEPLOYMENT_TARGET="${IPHONEOS_DEPLOYMENT_TARGET:-17.0}" \
        cargo build --release --target "$TARGET" \
            --manifest-path "$WORK/horizon-ios-bridge/Cargo.toml" > "$WORK/cargo-build.log" 2>&1; then
        echo "cargo build failed; first errors:"
        grep -E "^error(\[|:)" "$WORK/cargo-build.log" | head -30 | while IFS= read -r line; do
            echo "::error::${line}"
        done
        echo "::error::cargo tail:"
        tail -40 "$WORK/cargo-build.log" | while IFS= read -r line; do echo "::error::${line}"; done
        exit 1
    fi
    tail -5 "$WORK/cargo-build.log"
    LIB="$CARGO_TARGET_DIR/$TARGET/release/libhorizon_ios_bridge.a"
else
    echo "== Horizon engine (stub): no upstream sources configured =="
    echo "   Set POJARUSH_HORIZON_REPO + POJARUSH_WINIT_DIR for the real engine (see docs/BUILDING_IPA.md)."
    rustup target add "$TARGET"
    cargo build --release --target "$TARGET" --manifest-path "$ENGINE_DIR/stub/Cargo.toml"
    LIB="$ENGINE_DIR/stub/target/$TARGET/release/libhorizon_ios_stub.a"
fi

test -f "$LIB" || { echo "static library not produced: $LIB" >&2; exit 1; }

HEADERS_DIR="$(mktemp -d)"
cp "$ENGINE_DIR/bridge/include/pojarush_horizon.h" "$HEADERS_DIR/"
# No module.modulemap here on purpose: PojarushCore.xcframework carries one
# merged modulemap declaring both modules. Two modulemaps collide when Xcode
# copies both frameworks' headers into the app target's single include/
# ("Multiple commands produce .../include/module.modulemap").

rm -rf "$OUT"
xcodebuild -create-xcframework \
  -library "$LIB" \
  -headers "$HEADERS_DIR" \
  -output "$OUT"

rm -rf "$HEADERS_DIR"
echo "OK ($MODE): $OUT"
