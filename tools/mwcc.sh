#!/bin/bash
# Run Metrowerks mwccpsp under wibo. usage: MWCC_BUILD=219 tools/mwcc.sh [mwcc args...]
# Flags of the game: -O4,p -sdatathreshold 0 (EU builds BOOT, libduel_eng, libduel_draw with -O4,s; exdocs/eu-map.md)
# A source whose header has `// @cc gcc` (SDK code that GCC compiled) goes to tools/psp_gcc.sh instead, so every
# tool that compiles through this script follows the marker.
HERE=$(cd "$(dirname "$0")" && pwd)
BUILD=${MWCC_BUILD:-219}
# the game version (tools/version.py): a caller that does not pass -DVERSION= gets the one of $VERSION (default jp).
# Without it every VERSION_* name would be 0 in #if and the JP branches would compile silently.
case " $* " in *" -DVERSION="*) ;; *) V=$(echo "${VERSION:-jp}" | tr a-z A-Z); set -- "$@" "-DVERSION=VERSION_$V" -include version.h;; esac
for a in "$@"; do
  case "$a" in *.c) head -20 "$a" 2>/dev/null | grep -q '^// @cc gcc' && exec "$HERE/psp_gcc.sh" "$@";; esac
done
exec "$HERE/ext/wibo" "$HERE/ext/mwccpsp_$BUILD/mwccpsp.exe" "$@"
