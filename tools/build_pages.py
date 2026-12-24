#!/usr/bin/env python3
"""Build the full GitHub Pages site for Novum Pivot OS.

    python3 tools/build_pages.py <outdir>

Output layout (all self-contained, no external requests):
    index.html        设计手册（打开停在最顶部 · 中英跟随浏览器）
    manual.html       同一本手册（便于旧链接 / 目录引用）
    site.html         项目落地页（仓库根 index.html，链接改写为 .html）
    screens.html      32 屏截图浏览页
    shots/*.png       原始 320x480 截图 + 拼图
    docs/index.html   文档目录
    docs/*.md         原始 Markdown
    docs/*.html       渲染后的文档页
    assets/brand/*    品牌资源
    assets/mark.png   手册封面标记
"""
import shutil
import subprocess
import sys
from pathlib import Path

import markdown

ROOT = Path(__file__).resolve().parent.parent
SHELL = """<!doctype html><html lang="zh-CN"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>{title}</title>
<style>
:root{{--bg:#0E1116;--panel:#151C24;--line:#263140;--t1:#E6EDF3;--t2:#9AA7B4;--t3:#6B7785;--acc:#3FB6A8}}
*{{box-sizing:border-box}}
body{{margin:0;background:var(--bg);color:var(--t1);font:16px/1.7 -apple-system,"Segoe UI","Noto Sans SC",sans-serif}}
a{{color:var(--acc);text-decoration:none}}
.wrap{{max-width:1080px;margin:0 auto;padding:36px 22px 80px}}
.top{{display:flex;align-items:center;gap:12px;padding:14px 0 26px;border-bottom:1px solid var(--line);margin-bottom:30px}}
.top img{{width:30px;height:30px}}
.top b{{letter-spacing:.02em}}
.top nav{{margin-left:auto;display:flex;gap:18px;font-size:14px;color:var(--t2)}}
h1{{font-size:28px;margin:0 0 10px;letter-spacing:-.3px}}
h2{{font-size:18px;margin:34px 0 10px}}
p,li{{color:var(--t2)}}
code{{background:#1C2632;border-radius:6px;padding:1px 6px;font-size:13px;color:#cfe3df}}
pre{{background:#111820;border:1px solid var(--line);border-radius:12px;padding:14px 16px;overflow:auto}}
pre code{{background:none;padding:0}}
table{{width:100%;border-collapse:collapse;font-size:14px;margin:14px 0}}
th,td{{text-align:left;padding:8px 10px;border-bottom:1px solid var(--line);color:var(--t2)}}
th{{color:var(--t1);font-weight:600;font-size:13px;letter-spacing:.04em;text-transform:uppercase}}
.grid{{display:grid;grid-template-columns:repeat(auto-fill,minmax(210px,1fr));gap:18px;margin-top:22px}}
figure{{margin:0;background:var(--panel);border:1px solid var(--line);border-radius:14px;padding:12px}}
figure img{{width:100%;border-radius:8px;display:block;background:#000}}
figcaption{{font-size:12.5px;color:var(--t3);margin-top:8px;text-align:center}}
</style></head><body><div class="wrap">
<div class="top"><img src="{prefix}assets/brand/mark-duo.svg" alt=""><b>Novum Pivot OS</b>
<nav><a href="{prefix}index.html">设计手册</a><a href="{prefix}screens.html">界面截图</a><a href="{prefix}docs/">文档</a><a href="{prefix}site.html">项目简介</a></nav></div>
{body}
</div></body></html>"""

SHOT_TITLES = {
    "01_launcher": "启动器", "01b_launcher_page2": "启动器（第 2 页）", "02_notes": "笔记",
    "03_calculator": "计算器", "04_todo": "任务", "05_calendar": "日历", "06_timer": "计时器",
    "07_stopwatch": "秒表", "08_converter": "单位换算", "09_store": "应用商店", "10_settings": "设置",
    "11_weather": "天气", "12_clock": "时钟", "13_files": "文件", "14_music": "音乐", "15_ai": "AI 助手",
    "16_about": "关于设备", "17_launcher_light": "启动器（浅色）", "18_settings_light": "设置（浅色）",
    "20_pomodoro": "番茄钟", "21_snake": "贪吃蛇", "22_reader": "阅读器", "23_sketch": "涂鸦",
    "24_store_detail": "应用详情", "25_launcher_en": "启动器（英文）",
}


def page(out: Path, name: str, title: str, body: str, prefix: str = "") -> None:
    (out / name).write_text(SHELL.format(title=title, body=body, prefix=prefix), encoding="utf-8")


def main() -> int:
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    out = Path(sys.argv[1]).resolve()
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    (out / ".nojekyll").write_text("", encoding="utf-8")

    # 1) manual: build once, publish twice
    subprocess.run([sys.executable, str(ROOT / "tools" / "build_manual_page.py"),
                    str(ROOT / "manual-v1.9.html"), str(out)], check=True,
                   stdout=subprocess.DEVNULL)
    shutil.copyfile(out / "index.html", out / "manual.html")

    # 2) brand + shots
    shutil.copytree(ROOT / "assets" / "brand", out / "assets" / "brand")
    shutil.copytree(ROOT / "shots", out / "shots")

    # 3) landing page (repo index.html) with .html links
    land = (ROOT / "index.html").read_text(encoding="utf-8")
    land = land.replace("manual-v1.9.html", "manual.html")
    for md in sorted((ROOT / "docs").glob("*.md")):
        land = land.replace(f'docs/{md.name}', f'docs/{md.stem}.html')
    (out / "site.html").write_text(land, encoding="utf-8")

    # 4) screens gallery
    shots = sorted(p for p in (ROOT / "shots").glob("*.png") if p.name != "contact_sheet.png")
    figs = []
    for p in shots:
        t = SHOT_TITLES.get(p.stem, p.stem)
        figs.append(f'<figure><img src="shots/{p.name}" alt="{t}" loading="lazy">'
                    f'<figcaption>{t} · 320×480</figcaption></figure>')
    page(out, "screens.html", "Novum Pivot OS — 界面截图",
         f'<h1>界面截图</h1><p>模拟器逐屏渲染，原生 320×480，深浅两套主题。<br>'
         f'<a href="shots/contact_sheet.png">看拼图总览 →</a></p>'
         f'<div class="grid">{"".join(figs)}</div>')

    # 5) docs
    docs_out = out / "docs"
    docs_out.mkdir()
    cards = []
    for md in sorted((ROOT / "docs").glob("*.md")):
        raw = md.read_text(encoding="utf-8")
        (docs_out / md.name).write_text(raw, encoding="utf-8")
        first = next((l.lstrip("# ").strip() for l in raw.splitlines() if l.startswith("#")), md.stem)
        lines = raw.splitlines()
        if lines and lines[0].startswith("# "):
            lines = lines[1:]
        body_md = "\n".join(lines)
        html = markdown.markdown(body_md, extensions=["tables", "fenced_code", "toc"])
        page(docs_out, md.stem + ".html", f"Novum Pivot OS — {first}",
             f'<h1>{first}</h1><div class="doc">{html}</div>', prefix="../")
        cards.append(f'<a class="card" href="{md.stem}.html">{md.stem}<br>'
                     f'<span style="font-size:13px;color:var(--t3)">{first}</span></a>')
    page(docs_out, "index.html", "Novum Pivot OS — 文档目录",
         '<h1>文档</h1><p>架构 / 应用商店 / 脚本应用 / 构建自检 / 引脚 / 节奏。</p>'
         '<div class="grid">' + "".join(
             c.replace('class="card"', 'class="card" style="display:block;background:var(--panel);'
                                        'border:1px solid var(--line);border-radius:14px;padding:16px"')
             for c in cards) + "</div>", prefix="../")

    total = sum(f.stat().st_size for f in out.rglob("*") if f.is_file())
    print(f"built {out} — {len(shots)} shots, 6 docs, {total/1024/1024:.2f} MB")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
