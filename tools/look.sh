#!/bin/bash
# usage: look.sh script... ; runs look scripts in parallel and writes run/<script>/*.jpg plus a contact sheet
cd "$(dirname "$0")/.."
for t in "$@"; do ( mkdir -p run/$t; cd run/$t; rm -f *.ppm *.jpg; timeout 100 ../../Gloamherd.exe --script ../../tests/$t.txt > log.txt 2>&1; grep -E "FAIL|perf" log.txt; for f in *.ppm; do ffmpeg -v error -y -i $f -q:v 2 ${f%.ppm}.jpg & done; wait; rm -f *.ppm; n=$(ls *.jpg | wc -l); ffmpeg -v error -y -pattern_type sequence -f concat -safe 0 -i <(for f in $PWD/*.jpg; do echo "file '$(cygpath -m $f)'"; done) -vf "scale=1200:-1,tile=2x$(((n+1)/2))" -frames:v 1 -q:v 3 sheet_.jpg 2>/dev/null || python -c "
import glob
from PIL import Image
f=sorted(x for x in glob.glob('*.jpg') if 'sheet' not in x); w,h=1200,675
s=Image.new('RGB',(w*2,h*((len(f)+1)//2)))
for i,x in enumerate(f): s.paste(Image.open(x).resize((w,h)),((i%2)*w,(i//2)*h))
s.save('sheet_.jpg',quality=88)" ) & done; wait
