#!/usr/bin/env python3
"""Build the GitHub Pages copy of the design manual.

Inlines remote images (the published page must not depend on media.doubao.com),
adds a small link back to the repository, and writes <out>/index.html.
Usage: tools/build_manual_page.py [src.html] [out-dir]
"""
import base64, os, re, sys, urllib.request

src = sys.argv[1] if len(sys.argv) > 1 else "manual-v1.9.html"
out = sys.argv[2] if len(sys.argv) > 2 else "/tmp/pages"
html = open(src, encoding="utf-8").read()

A = re.compile(r'src="(https://media\.doubao\.com[^"]+)"')
urls = list(dict.fromkeys(A.findall(html)))
assets = os.path.join(out, "assets")
os.makedirs(assets, exist_ok=True)
for i, url in enumerate(urls):
    try:
        data = urllib.request.urlopen(url, timeout=40).read()
    except Exception as e:
        print(f"  ! could not fetch {url[:60]}… ({e})")
        continue
    ext = "png" if data[:4] == b"\x89PNG" else "jpg" if data[:2] == b"\xff\xd8" else "webp"
    name = f"mark{'' if i == 0 else i}.{ext}"
    open(os.path.join(assets, name), "wb").write(data)
    html = html.replace(url, f"assets/{name}")
    print(f"  saved assets/{name} ({len(data)//1024} KB)")
left = len(re.findall(r'media\.doubao\.com', html))
if left:
    print(f"  warning: {left} remote reference(s) left")

bar = ('<div style="position:fixed;right:12px;bottom:12px;z-index:99;'
       'font:12px/1.4 system-ui,sans-serif">'
       '<a href="https://github.com/MasterMcRae/novum-pivot-os" '
       'style="color:#3FB6A8;text-decoration:none;background:#0E1116;'
       'border:1px solid #263140;border-radius:8px;padding:6px 10px">'
       'Novum Pivot OS · GitHub →</a></div>')
html = html.replace("</body>", bar + "</body>", 1) if "</body>" in html else html + bar

os.makedirs(out, exist_ok=True)
open(os.path.join(out, "index.html"), "w", encoding="utf-8").write(html)
open(os.path.join(out, ".nojekyll"), "w").close()
print(f"wrote {out}/index.html  {len(html)//1024} KB")
