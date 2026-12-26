#!/usr/bin/env bash
# Verifica referências estáticas fora das rotinas com guarda de versão.
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ -n ${JAVA_HOME:-} ]]; then export PATH="$JAVA_HOME/bin:$PATH"; fi
SDK="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-}}"
: "${SDK:?Defina ANDROID_HOME com o diretório do Android SDK}"
BT="$SDK/build-tools/34.0.0"
src=app/src/main/java/br/lume/tv
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/gen" "$tmp/out"
bash tools/test-center.sh
javac -encoding UTF-8 -d "$tmp/out" "$src/NowControls.java" tools/NowControlsTest.java
java -cp "$tmp/out" br.lume.tv.NowControlsTest
echo '<manifest package="br.lume.tv" xmlns:android="http://schemas.android.com/apk/res/android"><application/></manifest>' > "$tmp/AndroidManifest.xml"
"$BT/aapt2" compile --dir app/src/main/res -o "$tmp/res.zip"
"$BT/aapt2" link -I "$SDK/platforms/android-34/android.jar" --manifest "$tmp/AndroidManifest.xml" --java "$tmp/gen" -o "$tmp/res.apk" "$tmp/res.zip"
compile() {
    local api="$1"
    shift
    javac -source 8 -target 8 -proc:none -encoding UTF-8 \
        -bootclasspath "$SDK/platforms/android-$api/android.jar" \
        -classpath "$tmp/out:$BT/core-lambda-stubs.jar" -d "$tmp/out" "$@"
}
compile 34 "$src/SdkCalls.java"
mapfile -t files < <(find app/src/main/java "$tmp/gen" -name '*.java' ! -name 'SdkCalls.java')
for api in 21 25; do
    compile "$api" "${files[@]}"
    echo "OK • API $api fora de SdkCalls.java"
done
