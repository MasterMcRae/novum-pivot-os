#!/usr/bin/env python3
"""Tile shots/*.bmp into one review sheet: python3 tools/contact_sheet.py out.png"""
import sys, glob
from PIL import Image

files = sorted(glob.glob("shots/*.bmp"))
if not files:
    files = sorted(f for f in glob.glob("shots/*.png") if "contact_sheet" not in f)
if not files:
    sys.exit("no shots/*.bmp or *.png — run ./sim/out/np_sim shots first")
ims = [Image.open(f).convert("RGB") for f in files]
cols = 6
rows = (len(ims) + cols - 1) // cols
g = 14
sheet = Image.new("RGB", (cols * 320 + (cols + 1) * g, rows * 480 + (rows + 1) * g), "#eceeec")
for i, im in enumerate(ims):
    sheet.paste(im, (g + (i % cols) * (320 + g), g + (i // cols) * (480 + g)))
out = sys.argv[1] if len(sys.argv) > 1 else "shots/contact_sheet.png"
sheet.save(out)
print(out, sheet.size)
