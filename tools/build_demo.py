#!/usr/bin/env python3
"""OMEGA web demo: web/demo.html + web/omega-engine.js -> docs/demo/index.html (one file; fonts from docs/fonts)."""
import pathlib
R = pathlib.Path(__file__).resolve().parent.parent
html = (R / 'web' / 'demo.html').read_text()
eng = (R / 'web' / 'omega-engine.js').read_text()
assert '</script' not in eng
html = html.replace('/*ENGINE*/', eng)
out = R / 'docs' / 'demo' / 'index.html'
out.parent.mkdir(parents=True, exist_ok=True)
out.write_text(html)
print(out, len(html))
