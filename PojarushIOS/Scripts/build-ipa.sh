#!/usr/bin/env bash
# Builds Pojarush_Test3 for iOS and packages a sideloadable .ipa
# (Payload/PojarushIOS.app zipped).
#
#   ./PojarushIOS/Scripts/build-ipa.sh
#
# Environment:
#   BUNDLE_ID          bundle id override (default com.wanderstest3.pojarush.ios)
#                      For installing with a free personal Apple ID / AltStore /
#                      SideStore, pick a unique id you own, e.g. com.seunome.pojarush.
#   DEVELOPMENT_TEAM   Apple team id (only needed for a signed build)
#   SIGNING_IDENTITY   e.g. "Apple Development: you@example.com (TEAMID)"
#   PROVISIONING_PROFILE  path to a .mobileprovision (signed builds)
#
# Without signing variables the build is UNSIGNED (CODE_SIGNING_ALLOWED=NO):
# the .ipa is re-signed by AltStore / SideStore / a personal-team Xcode build /
# TrollStore on the device. With DEVELOPMENT_TEAM set, xcodebuild signs it.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
IOS_ROOT="$(cd "$HERE/.." && pwd)"
cd "$IOS_ROOT"

export BUNDLE_ID="${BUNDLE_ID:-com.wanderstest3.pojarush.ios}"
IPA_NAME="${IPA_NAME:-Pojarush_Test3-iOS}"
DD="$IOS_ROOT/build/DerivedData"
# NOTE: the bundle inside the zip must be Payload/<Product>.app (PojarushIOS.app).

command -v xcodebuild >/dev/null 2>&1 || { echo "xcodebuild not found: this script runs on macOS with full Xcode." >&2; exit 1; }
command -v xcodegen >/dev/null 2>&1 || { echo "xcodegen not found: brew install xcodegen" >&2; exit 1; }

"$HERE/build-core.sh"

echo "== Generating Xcode project (BUNDLE_ID=$BUNDLE_ID) =="
xcodegen generate --spec "$IOS_ROOT/project.yml" --project "$IOS_ROOT"

SIGN_ARGS=(CODE_SIGNING_ALLOWED=NO CODE_SIGNING_REQUIRED=NO)
if [ -n "${DEVELOPMENT_TEAM:-}" ]; then
  echo "== Signed build for team $DEVELOPMENT_TEAM =="
  SIGN_ARGS=(DEVELOPMENT_TEAM="$DEVELOPMENT_TEAM" CODE_SIGN_STYLE=Manual)
  [ -n "${SIGNING_IDENTITY:-}" ] && SIGN_ARGS+=(CODE_SIGN_IDENTITY="$SIGNING_IDENTITY")
  if [ -n "${PROVISIONING_PROFILE:-}" ]; then
    SIGN_ARGS+=(PROVISIONING_PROFILE_SPECIFIER="")
    SIGN_ARGS+=("PROVISIONING_PROFILE=$PROVISIONING_PROFILE")
  fi
else
  echo "== Unsigned build (re-sign on install: AltStore/SideStore/Xcode pessoal/TrollStore) =="
fi

rm -rf "$IOS_ROOT/build"
mkdir -p "$IOS_ROOT/build"
set +e
xcodebuild build \
  -project "$IOS_ROOT/PojarushIOS.xcodeproj" \
  -scheme PojarushIOS \
  -configuration Release \
  -sdk iphoneos \
  -destination "generic/platform=iOS" \
  -derivedDataPath "$DD" \
  "PRODUCT_BUNDLE_IDENTIFIER=$BUNDLE_ID" \
  "${SIGN_ARGS[@]}" \
  2>&1 | tee "$IOS_ROOT/build/xcodebuild.log" | tail -n 60
BUILD_STATUS=${PIPESTATUS[0]}
set -e
if [ "$BUILD_STATUS" -ne 0 ]; then
  echo "xcodebuild failed ($BUILD_STATUS); full log kept at build/xcodebuild.log" >&2
  grep -E "error:" "$IOS_ROOT/build/xcodebuild.log" | head -n 80 >&2 || true
  # Surface compiler errors as GitHub Actions annotations (readable via the
  # check-runs API even where raw step logs/artifacts are unreachable).
  grep -E "error:" "$IOS_ROOT/build/xcodebuild.log" | head -n 40 | while IFS= read -r line; do
    clean="$(printf '%s' "$line" | sed 's/%/%25/g; s/\r$//' | cut -c1-480)"
    echo "::error title=xcodebuild::$clean"
  done
  exit "$BUILD_STATUS"
fi

BUILT_APP="$(find "$DD/Build/Products" -maxdepth 2 -name 'PojarushIOS.app' | head -n 1)"
test -n "$BUILT_APP" || { echo "PojarushIOS.app not found under $DD/Build/Products" >&2; exit 1; }

mkdir -p "$IOS_ROOT/build/Payload"
cp -R "$BUILT_APP" "$IOS_ROOT/build/Payload/"

IPA_PATH="$IOS_ROOT/build/$IPA_NAME.ipa"
rm -f "$IPA_PATH"
(cd "$IOS_ROOT/build" && zip -qry "$IPA_PATH" Payload)
echo "OK: $IPA_PATH"
ls -lh "$IPA_PATH"
