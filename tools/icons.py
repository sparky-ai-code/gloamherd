# Enlarges icons from run/atlas/atlas.rgba. usage: icons.py out.jpg columns first last+1 (creature numbers), or food
import sys
from PIL import Image
C, K = 128, 16; im = Image.frombytes('RGBA', (C * K, C * K), open('run/atlas/atlas.rgba', 'rb').read())
FOODS, SPECIES = 26, 72
def cell(k):
    c = im.crop(((k % K) * C, (k // K) * C, (k % K) * C + C, (k // K) * C + C)).transpose(Image.FLIP_TOP_BOTTOM); b = Image.new('RGBA', (C, C), (62, 68, 76, 255)); b.alpha_composite(c); return b.convert('RGB')
out, cols = sys.argv[1], int(sys.argv[2]); ids = list(range(FOODS)) if sys.argv[3] == 'food' else [FOODS + SPECIES + s for s in range(int(sys.argv[3]), int(sys.argv[4]))]; z = 256
s = Image.new('RGB', (cols * z, (len(ids) + cols - 1) // cols * z))
for i, k in enumerate(ids): s.paste(cell(k).resize((z, z), Image.LANCZOS), (i % cols * z, i // cols * z))
s.save(out, quality=90)
