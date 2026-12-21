#!/usr/bin/env bash
# Prepara o ambiente de build do VR Menu:
#   * baixa o OpenOrbis PS4 Toolchain (headers, libs stub e create-fself)
#   * baixa o GoldHEN_Plugins_SDK para external/
# Requer clang/lld/llvm instalados no sistema:
#   Debian/Ubuntu: sudo apt install clang lld llvm make git wget tar
set -euo pipefail

cd "$(dirname "$0")/.."

OO_URL="https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/download/v0.5.4/toolchain-llvm-18.tar.gz"

if ! command -v clang >/dev/null || ! command -v ld.lld >/dev/null; then
    echo "ERRO: clang/lld nao encontrados. Instale com:" >&2
    echo "  sudo apt install clang lld llvm" >&2
    exit 1
fi

mkdir -p OpenOrbis
if [ ! -f openorbis_toolchain.tar.gz ]; then
    echo "[setup] Baixando OpenOrbis PS4 Toolchain..."
    wget -q "$OO_URL" -O openorbis_toolchain.tar.gz
fi
echo "[setup] Extraindo toolchain..."
tar -xzf openorbis_toolchain.tar.gz -C OpenOrbis

# O tarball pode ter uma pasta raiz (PS4Toolchain/); ache a raiz real:
# a pasta que contem include/ e link.x ao mesmo tempo.
OO_ROOT=""
for d in "$PWD"/OpenOrbis/ "$PWD"/OpenOrbis/*/; do
    if [ -e "${d}include" ] && [ -e "${d}link.x" ]; then
        OO_ROOT="${d%/}"
        break
    fi
done
if [ -z "$OO_ROOT" ]; then
    echo "ERRO: nao achei include/ + link.x dentro de OpenOrbis/" >&2
    exit 1
fi
echo "export OO_PS4_TOOLCHAIN=$OO_ROOT"

if [ ! -e external/GoldHEN_Plugins_SDK/include/GoldHEN.h ]; then
    echo "[setup] Clonando GoldHEN_Plugins_SDK..."
    mkdir -p external
    git clone --depth 1 https://github.com/GoldHEN/GoldHEN_Plugins_SDK.git \
        external/GoldHEN_Plugins_SDK
fi

echo "[setup] Pronto. Para compilar:"
echo "  export OO_PS4_TOOLCHAIN=$OO_ROOT"
echo "  make"
