#!/usr/bin/env python3
"""
V0.3 overlay sanity check: draws the editor's final overlay geometry
(exactly the fractions used in TlmEditor::resized()) onto copies of the
background plates, so a human can verify the live knobs sit concentric
with the baked ones. Output: tools/v03_overlay_check.png (home) and
tools/v03_overlay_check_fx.png (FX page).
"""
import os
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
RES = os.path.join(HERE, "..", "source", "tlm", "resources")
W, H = 1920, 1200

def knob(d, cx, cy, dfrac):
    # diameter is a width-fraction in the editor; in image px it is
    # dfrac*W on both axes (the image is the editor at the same 1.6 aspect)
    r = dfrac * W / 2
    d.ellipse([cx * W - r, cy * H - r, cx * W + r, cy * H + r], outline=(255, 40, 40), width=3)
    d.line([cx * W - 8, cy * H, cx * W + 8, cy * H], fill=(255, 40, 40), width=2)
    d.line([cx * W, cy * H - 8, cx * W, cy * H + 8], fill=(255, 40, 40), width=2)

def rect(d, x, y, w, h, colour):
    d.rectangle([x * W, y * H, (x + w) * W, (y + h) * H], outline=colour, width=3)

# ---------------------------------------------------------------- home
im = Image.open(os.path.join(RES, "home.jpg")).convert("RGB")
d = ImageDraw.Draw(im)
for cx, cy in [(0.0862, 0.3517), (0.1576, 0.3517), (0.0862, 0.4725), (0.1576, 0.4725),
               (0.8438, 0.3517), (0.9135, 0.3517), (0.8443, 0.4725)]:
    knob(d, cx, cy, 0.0557)
for cx, cy in [(0.1849, 0.8792), (0.4958, 0.8808), (0.8073, 0.8800)]:
    knob(d, cx, cy, 0.0578)
rect(d, 0.8740, 0.4330, 0.0560, 0.0500, (255, 140, 0))     # Layer B toggle
rect(d, 0.3844, 0.0525, 0.2302, 0.0767, (0, 200, 0))       # preset plate
rect(d, 0.7594, 0.0458, 0.1115, 0.0900, (0, 200, 0))       # chord plate
rect(d, 0.3520, 0.0480, 0.0340, 0.0860, (160, 0, 200))     # hitPrev
rect(d, 0.6170, 0.0480, 0.0340, 0.0860, (160, 0, 200))     # hitNext
rect(d, 0.2214, 0.4390, 0.5651, 0.0230, (40, 80, 255))     # light guide
rect(d, 0.220, 0.458, 0.568, 0.256, (120, 120, 120))       # keyboard
for cx, cy in [(0.2271, 0.8554), (0.5355, 0.8556), (0.8460, 0.8534)]:
    r = 10
    d.ellipse([cx * W - r, cy * H - r, cx * W + r, cy * H + r], outline=(255, 200, 0), width=3)
im.save(os.path.join(HERE, "v03_overlay_check.png"))

# ---------------------------------------------------------------- fx page
im = Image.open(os.path.join(RES, "fx.jpg")).convert("RGB")
d = ImageDraw.Draw(im)
cols = [0.1453, 0.3812, 0.6161, 0.8505]
togx = [0.1823, 0.4182, 0.6531, 0.8875]
for i, cx in enumerate(cols):
    for cy in (0.4063, 0.5725, 0.7421):
        knob(d, cx, cy, 0.0599)
    rect(d, togx[i], 0.3250, 0.0547, 0.0458, (255, 140, 0))  # module toggle
rect(d, 0.3844, 0.0525, 0.2302, 0.0767, (0, 200, 0))         # preset plate
rect(d, 0.0410, 0.1580, 0.0660, 0.0400, (160, 0, 200))       # HOME tab hit
rect(d, 0.1120, 0.1580, 0.0450, 0.0400, (160, 0, 200))       # FX tab hit
rect(d, 0.037, 0.888, 0.925, 0.064, (120, 120, 120))         # slim keyboard
im.save(os.path.join(HERE, "v03_overlay_check_fx.png"))
print("wrote tools/v03_overlay_check.png + tools/v03_overlay_check_fx.png")
