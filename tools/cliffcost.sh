#!/bin/bash
# Drawing time close to cliffs, old build against new, in turns; the middle value counts. usage: cliffcost.sh old.exe [rounds]
cd "$(dirname "$0")/.."; old=$(realpath "$1"); new=$(realpath Gloamherd.exe); mkdir -p run/cc; cd run/cc; : > old.txt; : > new.txt
printf 'new\nhour 10\ngod 9\ntp 382 -320 -90 40\nwait .3\ncost\ncost\ntp 135 306 0 30\nwait .3\ncost\ncost\n' > s.txt
for r in $(seq ${2:-4}); do for k in old new; do GLOAM_1080=1 "${!k}" --script s.txt | grep cost >> $k.txt; done; done
python -c "
import re,statistics as S
for i,n in enumerate(['Highfell','Shore']):
    v={k:[tuple(map(float,re.search(r': ([\d.]+) of the reference, ([\d.]+)',l).groups())) for j,l in enumerate(open(k+'.txt')) if j%4//2==i] for k in('old','new')}
    a,b=[S.median(x[0] for x in v[k]) for k in('old','new')]; print(f'{n:9} old {a:.2f} new {b:.2f} {100*(b/a-1):+.0f}%  ms', *[f'{S.median(x[1] for x in v[k]):.1f}' for k in('old','new')], ' spread', *[f'{min(x[0] for x in v[k]):.1f}-{max(x[0] for x in v[k]):.1f}' for k in('old','new')])"
