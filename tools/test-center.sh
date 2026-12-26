#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cat tools/ControlDeckTest.java > "$tmp/ControlDeckTest.java"
sed '/^package /d' app/src/main/java/br/lume/tv/ControlDeck.java >> "$tmp/ControlDeckTest.java"
java "$tmp/ControlDeckTest.java"
