#!/bin/sh
export VERSION=${VERSION:-us}  # follows the hand-maintained US tables (symbols/us, build/us/elf)
# asm_try.sh [--flags "..."] FUNC: compile the file that holds FUNC with -DNON_MATCHING and compare FUNC against the
# original, printing only the differing words (relocated operands are masked) and the summary line. Cheap on output:
# the inner loop of the matching work (docs/matching.md). MODULE env as in the other tools (default BOOT).
# usage: MODULE=libfield tools/asm_try.sh fbm_icon      sanity: tools/asm_try.sh --check
if [ "$1" = "--check" ]; then  # a matched BOOT function must report 0 differing words
    out=$(MODULE=BOOT "$0" anim_eval) || exit 1
    echo "$out" | grep -q ", 0 differing words" && echo "asm_try.sh: ok" && exit 0
    echo "asm_try.sh: sanity check failed: $out" >&2; exit 1
fi
FLAGS=""
if [ "$1" = "--flags" ]; then
    FLAGS="$2"; shift 2
fi
FN="$1"
[ "$2" = "--flags" ] && FLAGS="$3"
M=${MODULE:-BOOT}
L=$(grep "^$FN = " "symbols/$VERSION/$M.txt")
[ -n "$L" ] || { echo "asm_try.sh: $FN not in symbols/$VERSION/$M.txt" >&2; exit 1; }
A=$(echo "$L" | sed 's/.*= \(0x[0-9A-Fa-f]*\).*/\1/')
F=$(grep "^$FN = " "symbols/us/$M.txt" | grep -o 'src/[A-Za-z0-9_/]*\.c' | head -1)
[ -n "$F" ] || F=$(find "src/$M" -name '*.c' -exec grep -l "^[a-zA-Z].*[ *]$FN(" {} + | head -1)
[ -n "$F" ] || { echo "asm_try.sh: no source file for $FN" >&2; exit 1; }
if [ -z "$FLAGS" ]; then
    OPT=$(python3 tools/version.py --opt-flags "$M" "$F") || exit 1
    FLAGS="$OPT -sdatathreshold 0 -i include -DNON_MATCHING"
fi
python3 tools/mwcc_check.py "$F" "$FN" "$M" "$A" --flags "$FLAGS" 2>&1 |
    awk '/^!!/ { print; next } /orig [0-9a-f]+ +new [0-9a-f]+/ { if ($3 != $5 && $0 !~ /reloc/) print; next } { print }'
