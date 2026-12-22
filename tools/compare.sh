#!/bin/bash
# Renders tests/cmp.txt with an old and a new build and reports how far each picture moved. usage: compare.sh old.exe
cd "$(dirname "$0")/.."; old=$(realpath "$1")
for k in old new; do mkdir -p run/cmp_$k; done
(cd run/cmp_old; "$old" --script ../../tests/cmp.txt > log.txt 2>&1); (cd run/cmp_new; ../../Gloamherd.exe --script ../../tests/cmp.txt > log.txt 2>&1)
python tools/compare.py
