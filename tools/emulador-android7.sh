#!/usr/bin/env bash
# Emulador Android 7.1.1 (API 25) em 1280 × 720 para testar o Lume TV.
#
# Este script NÃO foi executado no ambiente em que o layout foi escrito: aquele
# sandbox não tinha acesso a dl.google.com e nenhum /dev/kvm. Ele existe para ser
# rodado na sua máquina (Linux, macOS ou WSL), onde o download é permitido.
#
# O que ele faz:
#   1. instala emulator, platform 25 e a imagem de sistema x86 API 25;
#   2. cria o AVD "lume-api25" (1280 × 720, formato de TV Box, 1 GB de RAM);
#   3. sobe o emulador com GPU por software (funciona sem placa dedicada);
#   4. opcionalmente instala o APK e abre o Lume TV.
#
# Uso:
#   bash tools/emulador-android7.sh              # só cria e sobe o emulador
#   bash tools/emulador-android7.sh app-debug.apk  # sobe e instala o APK
#   API=21 bash tools/emulador-android7.sh       # mesma coisa em Android 5.0
set -euo pipefail

API="${API:-25}"
NAME="${NAME:-lume-api$API}"
SDK="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-}}"
APK="${1:-}"

if [[ -z "$SDK" ]]; then
  cat >&2 <<'FIM'
Defina ANDROID_HOME (ou ANDROID_SDK_ROOT) com o diretório do Android SDK.
Exemplo:
  export ANDROID_HOME="$HOME/Android/Sdk"
  export PATH="$ANDROID_HOME/cmdline-tools/latest/bin:$ANDROID_HOME/platform-tools:$ANDROID_HOME/emulator:$PATH"
FIM
  exit 2
fi

if [[ -n "${JAVA_HOME:-}" ]]; then export PATH="$JAVA_HOME/bin:$PATH"; fi
SDKMANAGER="$SDK/cmdline-tools/latest/bin/sdkmanager"
[[ -x "$SDKMANAGER" ]] || SDKMANAGER="$SDK/tools/bin/sdkmanager"
AVDMANAGER="$SDK/cmdline-tools/latest/bin/avdmanager"
[[ -x "$AVDMANAGER" ]] || AVDMANAGER="$SDK/tools/bin/avdmanager"
for tool in "$SDKMANAGER" "$AVDMANAGER" "$SDK/emulator/emulator"; do
  [[ -x "$tool" ]] || { echo "Falta $tool. Instale as command-line tools do Android." >&2; exit 2; }
done

# 1. pacotes ---------------------------------------------------------------
# imagem "default" (sem Google Play) é menor e sobe mais rápido no RK3229 virtual
PACKAGES=(
  "platform-tools"
  "emulator"
  "platforms;android-$API"
  "system-images;android-$API;default;x86"
)
yes | "$SDKMANAGER" --licenses >/dev/null 2>&1 || true
"$SDKMANAGER" "${PACKAGES[@]}"

# 2. AVD -------------------------------------------------------------------
if ! "$AVDMANAGER" list avd | grep -q "Name: $NAME"; then
  echo no | "$AVDMANAGER" create avd \
    --name "$NAME" \
    --package "system-images;android-$API;default;x86" \
    --device "tv_720p" \
    --force
fi

CONFIG="$HOME/.android/avd/$NAME.avd/config.ini"
if [[ -f "$CONFIG" ]]; then
  {
    echo "hw.lcd.width=1280"
    echo "hw.lcd.height=720"
    echo "hw.lcd.density=213"
    echo "hw.ramSize=1024"
    echo "hw.keyboard=yes"
    echo "hw.dPad=yes"
    echo "hw.mainKeys=yes"
    echo "hw.gpu.enabled=yes"
    echo "hw.gpu.mode=swiftshader_indirect"
    echo "disk.dataPartition.size=2G"
  } >>"$CONFIG"
fi

# 3. emulador --------------------------------------------------------------
# -gpu swiftshader_indirect: renderização por software, sem depender de GPU
# -no-snapshot / -wipe-data: começa do zero, como uma TV Box recém-instalada
"$SDK/emulator/emulator" -avd "$NAME" \
  -gpu swiftshader_indirect \
  -no-snapshot -no-audio -no-boot-anim \
  -skin 1280x720 &
EMULATOR_PID=$!

echo "Aguardando o Android iniciar (pode levar 1 a 3 minutos)..."
"$SDK/platform-tools/adb" wait-for-device
until [[ "$("$SDK/platform-tools/adb" shell getprop sys.boot_completed 2>/dev/null | tr -d '\r')" == "1" ]]; do
  sleep 3
done
echo "Emulador pronto: Android $("$SDK/platform-tools/adb" shell getprop ro.build.version.release | tr -d '\r') / API $("$SDK/platform-tools/adb" shell getprop ro.build.version.sdk | tr -d '\r')"

if [[ -n "$APK" ]]; then
  [[ -f "$APK" ]] || { echo "APK não encontrado: $APK" >&2; exit 2; }
  "$SDK/platform-tools/adb" install -r "$APK"
  # O launcher precisa ser a tela inicial para receber a tecla HOME.
  "$SDK/platform-tools/adb" shell cmd package set-home-activity br.lume.tv/.HomeActivity 2>/dev/null || true
  "$SDK/platform-tools/adb" shell monkey -p br.lume.tv -c android.intent.category.LAUNCHER 1 >/dev/null
fi

cat <<FIM

Emulador "$NAME" em execução (PID $EMULATOR_PID).

Controle remoto pelo teclado:
  setas .................. D-pad
  Enter .................. OK
  Esc .................... Voltar
  M ...................... tecla Menu (Central de controle)
  F1 / PageUp / PageDown . volume

Acesso a notificações (para "Tocando agora"):
  "$SDK/platform-tools/adb" shell cmd notification allow_listener br.lume.tv/br.lume.tv.MediaService
  (ou use o diálogo do próprio launcher na primeira execução)

Para fechar: kill $EMULATOR_PID
FIM
