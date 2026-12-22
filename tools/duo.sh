#!/bin/bash
# Two games on this computer play one world together. usage: duo.sh name... ; runs tests/duo_<name>_a.txt (opens the world) and _b.txt (joins it)
cd "$(dirname "$0")/.."; n=0
for t in "$@"; do n=$((n+1)); for s in a b; do (mkdir -p run/duo_$t/$s; cd run/duo_$t/$s; rm -f shared.save; GLOAM_LOCAL=$n timeout 100 ../../../Gloamherd.exe --script ../../../tests/duo_${t}_$s.txt > log.txt 2>&1; echo "exit $?" >> log.txt) & done; done; wait
for t in "$@"; do for s in a b; do echo "== $t $s: $(tail -1 run/duo_$t/$s/log.txt)"; grep -E "FAIL|ok|print|found|=" run/duo_$t/$s/log.txt; done; done
