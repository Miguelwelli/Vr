#!/usr/bin/env bash
# Usa as mesmas versões do Gradle. O APK de teste coexiste com o launcher instalado.
set -euo pipefail
cd "$(dirname "$0")/.."
SDK="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-}}"
: "${SDK:?Informe ANDROID_HOME ou ANDROID_SDK_ROOT}"
if [[ -n ${JAVA_HOME:-} ]]; then export PATH="$JAVA_HOME/bin:$PATH"; fi
BT="$SDK/build-tools/34.0.0"
campo(){ awk -v campo="$1" '$1 == campo {print $2; exit}' app/build.gradle | tr -d "'"; }
min=$(campo minSdk)
target=$(campo targetSdk)
code=$(campo versionCode)
version=$(campo versionName)
API="$SDK/platforms/android-$(campo compileSdk)/android.jar"
pkg=$(campo applicationId)
name="LumeTV-$version"
label='Lume TV'
case "${1:-}" in
  --teste) pkg="$pkg.teste"; name="$name-Teste"; label='Lume TV Teste';;
  '') ;;
  *) echo 'Uso: bash build-lume.sh [--teste]' >&2; exit 2;;
esac
SRC="$PWD/app/src/main"
out="$PWD/build/local"
mkdir -p "$out"
w=$(mktemp -d "$out/tmp.XXXXXX")
trap 'rm -rf "$w"' EXIT
mkdir "$w/gen" "$w/classes" "$w/dex"
sed -e "s@<manifest @<manifest package=\"br.lume.tv\" @" -e "s@\${applicationId}@$pkg@g" -e "s@android:label=\"Lume TV\"@android:label=\"$label\"@" "$SRC/AndroidManifest.xml" > "$w/AndroidManifest.xml"
if [[ $pkg == *.teste ]]; then
  sed -i '/android.intent.category.HOME/d' "$w/AndroidManifest.xml"
fi
"$BT/aapt2" compile --dir "$SRC/res" -o "$w/res.zip"
"$BT/aapt2" link -I "$API" --min-sdk-version "$min" --target-sdk-version "$target" \
    --version-code "$code" --version-name "$version" --rename-manifest-package "$pkg" \
    -A "$SRC/assets" -0 mp3 --java "$w/gen" -o "$w/raw.apk" --manifest "$w/AndroidManifest.xml" "$w/res.zip"
mapfile -d '' sources < <(find "$SRC/java" "$w/gen" -name '*.java' -print0)
javac -proc:none -source 8 -target 8 -encoding UTF-8 -bootclasspath "$API" -classpath "$BT/core-lambda-stubs.jar" -d "$w/classes" "${sources[@]}"
(cd "$w/classes" && zip -rq "$w/app.jar" .)
"$BT/d8" --min-api "$min" --lib "$API" --output "$w/dex" "$w/app.jar"
(cd "$w/dex" && zip -q "$w/raw.apk" classes.dex)
"$BT/zipalign" -f -p 4 "$w/raw.apk" "$w/aligned.apk"
# Para atualizar uma instalação existente, use a chave original (nunca incluída).
key="${LUME_KEYSTORE:-$out/debug.jks}"
alias="${LUME_ALIAS:-androiddebugkey}"
if [[ -z ${LUME_KEYSTORE:-} ]]; then
  if [[ ! -f "$key" ]]; then
    keytool -genkeypair -alias androiddebugkey -keystore "$key" -storepass android -keypass android -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Android Debug, O=Android, C=US"
  fi
  export LUME_STORE_PASS=android LUME_KEY_PASS=android
else
  : "${LUME_STORE_PASS:?Defina a senha da chave original}"
  export LUME_KEY_PASS="${LUME_KEY_PASS:-$LUME_STORE_PASS}"
fi
apk="$out/$name.apk"
"$BT/apksigner" sign --ks "$key" --ks-key-alias "$alias" --ks-pass env:LUME_STORE_PASS --key-pass env:LUME_KEY_PASS --v4-signing-enabled false --out "$apk" "$w/aligned.apk"
"$BT/apksigner" verify --verbose "$apk"
"$BT/zipalign" -c 4 "$apk"
echo "$apk"
