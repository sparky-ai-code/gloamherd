# Puts screenshots next to each other. usage: sheet.py out.jpg columns a.jpg b.jpg ...
import sys
from PIL import Image
out, n, names = sys.argv[1], int(sys.argv[2]), sys.argv[3:]; w = 1900 // n; h = w * 9 // 16
S = Image.new('RGB', (w * n, h * ((len(names) + n - 1) // n)))
for i, x in enumerate(names): S.paste(Image.open(x).resize((w, h)), (w * (i % n), h * (i // n)))
S.save(out, quality=88)
