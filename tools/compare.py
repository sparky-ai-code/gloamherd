import glob, os
from PIL import Image, ImageChops, ImageStat
rows = []
for a in sorted(glob.glob('run/cmp_new/*.ppm')):
    n = os.path.basename(a); x = Image.open(a).convert('RGB'); y = Image.open('run/cmp_old/' + n).convert('RGB'); d = ImageChops.difference(x, y)
    print(f"{n[:-4]:18} mean {sum(ImageStat.Stat(d).mean) / 3:.2f} of 255, moved over 24: {sum(d.convert('L').histogram()[24:]) / (x.width * x.height) * 100:.2f}%"); rows.append((y, x, d.point(lambda v: min(255, v * 6))))
s = Image.new('RGB', (3 * 560, len(rows) * 315))
for j, r in enumerate(rows):
    for i, im in enumerate(r): s.paste(im.resize((560, 315)), (i * 560, j * 315))
s.save('run/cmp_new/sheet_.jpg')
