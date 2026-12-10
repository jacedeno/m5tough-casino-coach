"""Render the README images from the HTML sources with headless Chrome.

    uv run --with playwright python scripts/render-images.py

Uses the system Chrome (/usr/bin/google-chrome) so no Playwright browser
download is needed. Writes docs/assets/*.png.
"""
from pathlib import Path

from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parent.parent
ASSETS = ROOT / "docs" / "assets"
GUIDE = (ROOT / "docs" / "guide.html").as_uri()

# (output, page, selector or None for the full viewport, viewport width, height)
SHOTS = [
    ("cover.png", (ASSETS / "cover.html").as_uri(), None, 1280, 640),
    ("social-preview.png", (ASSETS / "cover.html").as_uri(), None, 1280, 640),
    ("guide-device.png", GUIDE, "header.hero", 1280, 900),
    ("guide-table.png", GUIDE, "#from-scratch", 1280, 900),
    ("guide-verdicts.png", GUIDE, "section.band:has(.vgrid)", 1280, 900),
    ("guide-chart.png", GUIDE, "section.band:has(#charts)", 1280, 900),
]

with sync_playwright() as p:
    browser = p.chromium.launch(executable_path="/usr/bin/google-chrome")
    for name, url, selector, w, h in SHOTS:
        # The social preview must stay under 1 MB, so it is rendered at 1x.
        scale = 1 if name == "social-preview.png" else 2
        page = browser.new_page(viewport={"width": w, "height": h},
                                device_scale_factor=scale, color_scheme="light")
        page.goto(url, wait_until="networkidle")
        page.evaluate("document.fonts.ready")
        page.add_style_tag(content=".blink{animation:none!important}")
        out = ASSETS / name
        if selector:
            page.locator(selector).screenshot(path=out)
        else:
            page.screenshot(path=out)
        print(f"{name}: {out.stat().st_size // 1024} KiB")
        page.close()
    browser.close()
