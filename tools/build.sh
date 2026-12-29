#!/usr/bin/env bash
# Builds a VaLas sketch with the pinned versions from docs/library-versions.md.
# Downloads only from GitHub. Usage: build.sh [sketch-dir]
# VALAS_CACHE sets where toolchains and output go (default ~/.cache/valas-build).
set -euo pipefail
WS=$(cd "$(dirname "$0")/.." && pwd)
SKETCH=$(cd "${1:-$WS/VaLas1.0/VaLas_Controller}" && pwd)
C=${VALAS_CACHE:-$HOME/.cache/valas-build}
GH=https://github.com
D=$C/data
P=$D/packages
CORE=$P/esp32/hardware/esp32/1.0.6
GCC=$P/esp32/tools/xtensa-esp32-elf-gcc/1.22.0-97-gc752ad5-5.2.0
ESPTOOL=$P/esp32/tools/esptool_py/3.0.0
CTAGS=$P/builtin/tools/ctags/5.8-arduino11

fetch() { # url dest-dir: unpack, dropping the top folder
  [ -e "$2" ] && return
  local t; t=$(mktemp -d "$C/tmp.XXXXXX")
  curl -fsSL --retry 3 -o "$t/a" "$1"
  mkdir "$t/x"
  case $1 in *.zip) unzip -q "$t/a" -d "$t/x" ;; *) tar xzf "$t/a" -C "$t/x" ;; esac
  mkdir -p "$(dirname "$2")"
  mv "$t"/x/* "$2"
  rm -rf "$t"
}
lib() { # repo commit name
  [ -e "$C/libs/$3" ] && return
  rm -rf "$C/libs/$3.part"
  git init -q "$C/libs/$3.part"
  git -C "$C/libs/$3.part" fetch -q --depth 1 "$GH/$1" "$2"
  git -C "$C/libs/$3.part" checkout -q FETCH_HEAD
  mv "$C/libs/$3.part" "$C/libs/$3"
}

mkdir -p "$C/libs" "$C/bin" "$D/user"
R=$GH/espressif/arduino-esp32/releases/download
pids=()
fetch $R/1.0.6/esp32-1.0.6.zip "$CORE" & pids+=($!)
fetch $R/1.0.5-rc5/xtensa-esp32-elf-linux64-1.22.0-97-gc752ad5-5.2.0.tar.gz "$GCC" & pids+=($!)
fetch $R/1.0.5-rc5/esptool-3.0.0.2-linux.tar.gz "$ESPTOOL" & pids+=($!)
fetch $GH/arduino/ctags/archive/refs/tags/5.8-arduino11.tar.gz "$C/ctags-src" & pids+=($!)
lib bblanchon/ArduinoJson 67b6797b6d19e944b01213926872f955f4b9d54d ArduinoJson & pids+=($!)
lib olikraus/U8g2_Arduino eadc90abe1c742f7cf9a6bde16d808532d2b5c12 U8g2 & pids+=($!)
lib coryjfowler/MCP_CAN_lib 5439f064f4e6e06265407807bf87df401442cc3a MCP_CAN_lib & pids+=($!)
lib Pedroalbuquerque/ESP32WebServer e20bbfa8b6bd7dbd07f66c28ebd51914d1213ed1 ESP32WebServer & pids+=($!)
for p in "${pids[@]}"; do wait "$p"; done

if [ ! -x "$C/bin/arduino-cli" ]; then
  curl -fsSL $GH/arduino/arduino-cli/releases/download/v1.3.1/arduino-cli_1.3.1_Linux_64bit.tar.gz | tar xz -C "$C/bin" arduino-cli
fi
if [ ! -x "$CTAGS/ctags" ]; then # new glibc headers clash with ctags' own __unused__ macro
  (cd "$C/ctags-src" && sed -i 's/__unused__/CT_UNUSED/g' ./*.c ./*.h && ./configure >/dev/null &&
    make CC="gcc -std=gnu89" CFLAGS="-w -O2" >/dev/null 2>&1)
  mkdir -p "$CTAGS" && cp "$C/ctags-src/ctags" "$CTAGS/"
fi
python3 -c 'import serial' 2>/dev/null || { echo "esptool needs pyserial: pip install pyserial" >&2; exit 1; }
if ! command -v python >/dev/null; then ln -sf "$(command -v python3)" "$C/bin/python"; fi # core 1.0.6 calls "python"
export PATH=$PATH:$C/bin

IDX=$R/1.0.6/package_esp32_index.json
[ -e "$D/package_esp32_index.json" ] || curl -fsSL -o "$D/package_esp32_index.json" "$IDX"
echo '{"packages":[]}' >"$D/package_index.json"
echo '{"libraries":[]}' >"$D/library_index.json"
cat >"$D/cfg.yaml" <<Y
board_manager: {additional_urls: ["$IDX"]}
directories: {data: "$D", user: "$D/user", downloads: "$D/staging"}
Y

OUT=$C/out/$(basename "$SKETCH")
# "serial-discovery / mdns-discovery not found" is harmless: those are only for uploading.
"$C/bin/arduino-cli" --config-file "$D/cfg.yaml" compile \
  -b "esp32:esp32:esp32:PSRAM=disabled,PartitionScheme=default,CPUFreq=240,FlashMode=qio,FlashFreq=80,FlashSize=4M,UploadSpeed=921600,DebugLevel=none" \
  --library "$C/libs/ArduinoJson" --library "$C/libs/U8g2" --library "$C/libs/MCP_CAN_lib" \
  --library "$C/libs/ESP32WebServer" --build-path "$OUT" "$SKETCH"
echo "Firmware: $OUT/$(basename "$SKETCH").ino.bin"
