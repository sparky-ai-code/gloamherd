#!/bin/bash
# Runs the logic scripts in parallel. usage: test.sh [names...]
cd "$(dirname "$0")/.."; T=("$@"); [ ${#T[@]} = 0 ] && T=(core ranch danger bosses behave combine helpers sizes clicks lands machines hazards cold fields breed boss1 boss2 boss3 boss4 boss5 boss6 boss7 boss8 boss9)
for t in "${T[@]}"; do (mkdir -p run/$t; cd run/$t; rm -f gloamherd.save; timeout 80 ../../Gloamherd.exe --script ../../tests/$t.txt > log.txt 2>&1; echo "exit $?" >> log.txt) & done; wait
for t in "${T[@]}"; do echo "== $t: $(tail -1 run/$t/log.txt)"; grep -E "FAIL|fight|perf" run/$t/log.txt; done
