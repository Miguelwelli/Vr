#!/usr/bin/env bash
# Builds the portable Rust core (PojarushCore) for iOS (arm64, device) and
# packs it as Frameworks/PojarushCore.xcframework, which the app links.
#
# Requires: rustup (https://rustup.rs), Xcode command line tools.
# Host tests run first: cargo test (logic parity with the Swift side).
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
IOS_ROOT="$(cd "$HERE/.." && pwd)"
CORE_DIR="$IOS_ROOT/PojarushCore"
TARGET="${POJARUSH_IOS_TARGET:-aarch64-apple-ios}"

command -v cargo >/dev/null 2>&1 || { echo "cargo not found: install Rust with https://rustup.rs" >&2; exit 1; }

echo "== Host tests =="
cargo test --manifest-path "$CORE_DIR/Cargo.toml" --release -q

echo "== Building $TARGET =="
rustup target add "$TARGET"
cargo build --release --target "$TARGET" --manifest-path "$CORE_DIR/Cargo.toml"

LIB="$CORE_DIR/target/$TARGET/release/libpojarush_core.a"
test -f "$LIB" || { echo "static library not produced: $LIB" >&2; exit 1; }

HEADERS_DIR="$(mktemp -d)"
cp "$CORE_DIR/include/pojarush_core.h" "$HEADERS_DIR/"
# One merged modulemap for both vendored static frameworks: Xcode copies
# every linked framework's headers into a single include/ dir, so a second
# module.modulemap (PojarushHorizon's) collides with this one ("Multiple
# commands produce .../include/module.modulemap"). build-horizon.sh therefore
# ships its header without a modulemap, and this map declares both modules.
cat > "$HEADERS_DIR/module.modulemap" <<'MAP'
framework module PojarushCore {
    header "pojarush_core.h"
    export *
}
module PojarushHorizon {
    header "pojarush_horizon.h"
    export *
}
MAP

rm -rf "$IOS_ROOT/Frameworks/PojarushCore.xcframework"
xcodebuild -create-xcframework \
  -library "$LIB" \
  -headers "$HEADERS_DIR" \
  -output "$IOS_ROOT/Frameworks/PojarushCore.xcframework"

rm -rf "$HEADERS_DIR"
echo "OK: $IOS_ROOT/Frameworks/PojarushCore.xcframework"

# The Horizon engine framework (PojarushHorizon.xcframework): real engine
# when POJARUSH_HORIZON_REPO/POJARUSH_WINIT_DIR are set (CI), stub otherwise.
"$HERE/build-horizon.sh"
