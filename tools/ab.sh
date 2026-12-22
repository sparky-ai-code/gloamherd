#!/bin/bash
# Speed of an old and a new build at the places in tests/ab.txt, taken in turns. Each time is weighed against a fixed reference job,
# and the quietest run counts, because heat and other programs slow the graphics chip down. usage: ab.sh old.exe [rounds]
cd "$(dirname "$0")/.."; old=$(realpath "$1"); new=$(realpath Gloamherd.exe); mkdir -p run/ab; cd run/ab; : > old.txt; : > new.txt
for r in $(seq ${2:-3}); do for k in old new; do GLOAM_1080=1 "${!k}" --script ../../tests/ab.txt | grep cost >> $k.txt; done; done
python - <<'P'
import re, collections
def rd(f):
    d = collections.OrderedDict()
    for l in open(f): m = re.search(r'at (\S+): ([\d.]+) of the reference, ([\d.]+)', l); d.setdefault(m[1], []).append((float(m[2]), float(m[3])))
    return d
a, b = rd('old.txt'), rd('new.txt'); lo = lambda v, i: min(x[i] for x in v); t = [0, 0]
for k in a:
    x, y = lo(a[k], 0), lo(b[k], 0); t[0] += x; t[1] += y
    print(f"{k:12} old {x:6.2f} new {y:6.2f} {100 * (y / x - 1):+4.0f}%   best ms {lo(a[k], 1):5.1f} {lo(b[k], 1):5.1f}   all old {[q[0] for q in a[k]]} new {[q[0] for q in b[k]]}")
print(f"average {100 * (t[1] / t[0] - 1):+.0f}%")
P
