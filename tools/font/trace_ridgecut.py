"""
Builds the game's text-effect font, Ridgecut, by tracing the specimen sheet (ridgecut_specimen.webp) into vector shapes.

Run:   python trace_ridgecut.py        (needs: pip install fonttools skia-pathops potracer pillow numpy scipy)
Makes:
  - ridgecut_svg/<name>.svg       one editable SVG per character (font units, y up, baseline at 0)
  - "fly me to the moon/assets/fonts/Ridgecut.otf"   the font the game uses
  - ridgecut_preview.png / ridgecut_crops.png        to check the result

The sheet must keep its rows: a title row, then the 6 character rows below (ROWS), then 2 sample-word rows.
The letters are plain flat shapes on purpose: colours, outline, shine and drop shadow are added in the game
("materials"), so they can be changed without redrawing the letters.
"""

import os

import numpy as np
import pathops
import potrace
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.recordingPen import RecordingPen
from fontTools.pens.t2CharStringPen import T2CharStringPen
from PIL import Image, ImageDraw, ImageFont, ImageFilter
from scipy import ndimage

HERE = os.path.dirname(os.path.abspath(__file__))
SPECIMEN = os.path.join(HERE, "ridgecut_specimen.webp")
SVG_DIR = os.path.join(HERE, "ridgecut_svg")
OUT_FONT = os.path.join(HERE, "..", "..", "fly me to the moon", "assets", "fonts", "Ridgecut.otf")

# Rows on the sheet, top to bottom (the title row above and the sample rows below are skipped)
ROWS = ["ABCDEFGHIJKLM", "NOPQRSTUVWXYZ", "abcdefghijklm", "nopqrstuvwxyz", "0123456789", "!?.,:;+-&%"]
FIRST_ROW = 1                   # band 0 is the title "RIDGECUT"
UPM, CAP = 1000, 700
UPSCALE = 4                     # trace at 4x so the curves come out smooth
SIDE_CAPS, SIDE_LOWER, SIDE_PUNCT = 40, 32, 36   # space on each side of a character, in font units


def find_bands(ink):
    rows = ink.any(axis=1)
    bands, start = [], None
    for y, v in enumerate(rows):
        if v and start is None:
            start = y
        if not v and start is not None:
            bands.append((start, y))
            start = None
    return bands


def glyph_clusters(ink, band):
    """Connected pieces in one row, grouped into characters by overlapping x ranges (so the dot joins its i)."""
    y0, y1 = band
    lab, n = ndimage.label(ink[y0:y1])
    pieces = []
    for i, sl in enumerate(ndimage.find_objects(lab), start=1):
        area = int((lab[sl] == i).sum())
        if area < 12:
            continue   # specks
        pieces.append({"x0": sl[1].start, "x1": sl[1].stop, "id": i})
    pieces.sort(key=lambda p: p["x0"])
    merged = []
    for p in pieces:   # pieces that overlap in x belong to the same character (i, j, ?, !, :, ;, %)
        if merged and min(merged[-1][1], p["x1"]) - max(merged[-1][0], p["x0"]) > 0.25 * min(merged[-1][1] - merged[-1][0], p["x1"] - p["x0"]):
            merged[-1][1] = max(merged[-1][1], p["x1"])
            merged[-1][2].append(p["id"])
        else:
            merged.append([p["x0"], p["x1"], [p["id"]]])
    out = []
    for x0, x1, ids in merged:
        mask = np.isin(lab, ids)
        ys = np.where(mask.any(axis=1))[0]
        out.append({"x0": x0, "x1": x1, "top": y0 + ys[0], "bottom": y0 + ys[-1] + 1, "mask": mask, "band_top": y0})
    return out


def trace(gray, cluster):
    """Potrace the cluster (only its own pixels) at UPSCALE; returns a pathops.Path in image pixel coordinates."""
    x0, x1 = cluster["x0"] - 2, cluster["x1"] + 2
    y0 = cluster["band_top"]
    mask = cluster["mask"][:, max(0, x0):x1]
    crop = gray[y0:y0 + mask.shape[0], max(0, x0):x1].astype(np.float32)
    crop = np.where(ndimage.binary_dilation(mask, iterations=2), crop, 255.0)     # hide neighbours' pixels
    big = Image.fromarray(crop.astype(np.uint8)).resize((crop.shape[1] * UPSCALE, crop.shape[0] * UPSCALE), Image.LANCZOS)
    bitmap = potrace.Bitmap(np.array(big) >= 128)
    plist = bitmap.trace(turdsize=12, alphamax=0.9, opticurve=True, opttolerance=0.2)
    path = pathops.Path()
    ox, oy = max(0, x0), y0
    pt = lambda p: (ox + p.x / UPSCALE, oy + p.y / UPSCALE)
    for curve in plist:
        path.moveTo(*pt(curve.start_point))
        for seg in curve.segments:
            if seg.is_corner:
                path.lineTo(*pt(seg.c))
                path.lineTo(*pt(seg.end_point))
            else:
                path.cubicTo(*pt(seg.c1), *pt(seg.c2), *pt(seg.end_point))
        path.close()
    return path


def to_font_units(path, baseline, scale, shift_x):
    """Flip y (image is y-down) and scale pixels into font units, then clean the outline."""
    rec = RecordingPen()
    path.draw(rec)
    out = pathops.Path()
    pen = out.getPen()
    conv = lambda p: ((p[0] - shift_x) * scale, (baseline - p[1]) * scale)
    for op, args in rec.value:
        getattr(pen, op)(*[conv(a) for a in args])
    return pathops.simplify(out, fix_winding=True, clockwise=False)


GLYPH_NAMES = {" ": "space", "!": "exclam", "?": "question", ".": "period", ",": "comma", ":": "colon", ";": "semicolon",
               "+": "plus", "-": "hyphen", "&": "ampersand", "%": "percent", "'": "quotesingle"}
DIGITS = ["zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"]


def glyph_name(ch):
    if ch in GLYPH_NAMES:
        return GLYPH_NAMES[ch]
    if ch.isdigit():
        return DIGITS[int(ch)]
    return ch


def svg_file_name(ch):
    """Upper and lower case can't share a file name on Windows, so lower case gets a suffix."""
    name = glyph_name(ch)
    return name + "_lower" if ch.islower() else name


def side_of(ch):
    if ch.isupper() or ch.isdigit():
        return SIDE_CAPS
    if ch.islower():
        return SIDE_LOWER
    return SIDE_PUNCT


def placed(path, ch):
    """The glyph moved so its left side bearing starts at x = 0; returns (points-recording, advance width)."""
    xmin, ymin, xmax, ymax = path.bounds
    side = side_of(ch)
    dx = side - xmin
    advance = int(round(xmax - xmin + 2 * side))
    rec = RecordingPen()
    path.draw(rec)
    moved = [(op, [(x + dx, y) for x, y in args]) for op, args in rec.value]
    return moved, advance


def write_svg(ch, moved, advance):
    """One editable SVG per character, in font units (1000 per em), with the baseline at y = 900 in SVG space."""
    top = 900
    d = []
    for op, args in moved:
        pts = " ".join("%.1f %.1f" % (x, top - y) for x, y in args)
        if op == "moveTo":
            d.append("M " + pts)
        elif op == "lineTo":
            d.append("L " + pts)
        elif op == "curveTo":
            d.append("C " + pts)
        elif op == "qCurveTo":
            d.append("Q " + pts)
        elif op == "closePath":
            d.append("Z")
    svg = ('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %d 1160" width="%d" height="1160">\n'
           '  <!-- Ridgecut "%s": font units, baseline at y=900, cap height 700. Edit the path, then rebuild the font. -->\n'
           '  <path d="%s" fill="#000000"/>\n</svg>\n') % (advance, advance, ch, " ".join(d))
    with open(os.path.join(SVG_DIR, svg_file_name(ch) + ".svg"), "w", encoding="utf-8") as f:
        f.write(svg)


def main():
    gray = np.array(Image.open(SPECIMEN).convert("L"))
    ink = gray < 128
    bands = find_bands(ink)
    assert len(bands) >= FIRST_ROW + len(ROWS), "expected at least %d rows, found %d" % (FIRST_ROW + len(ROWS), len(bands))
    bands = bands[FIRST_ROW:FIRST_ROW + len(ROWS)]
    rows = [glyph_clusters(ink, b) for b in bands]
    for i, chars in enumerate(ROWS):
        assert len(rows[i]) == len(chars), "row %d (%s): found %d shapes for %d characters" % (i, chars, len(rows[i]), len(chars))

    # Baseline of each row = the most common bottom edge (letters with tails below it are the minority)
    baselines = [float(np.median([c["bottom"] for c in r])) for r in rows]
    baselines[5] = rows[5][ROWS[5].index(".")]["bottom"]
    cap_px = np.median([baselines[0] - c["top"] for c in rows[0]])
    scale = CAP / cap_px
    x_height = float(np.median([baselines[3] - c["top"] for c, ch in zip(rows[3], ROWS[3]) if ch in "nouvwxz"]) * scale)

    os.makedirs(SVG_DIR, exist_ok=True)
    glyphs, crops = {}, []
    for r, (row, chars) in enumerate(zip(rows, ROWS)):
        for cluster, ch in zip(row, chars):
            glyphs[ch] = to_font_units(trace(gray, cluster), baselines[r], scale, cluster["x0"])
            crops.append((ch, cluster))
    glyphs["'"] = apostrophe(glyphs)

    build_font(glyphs, x_height)
    preview()
    contact_sheet(gray, crops)


def apostrophe(glyphs):
    """The sheet has no apostrophe: use the comma, raised to the top of the capitals."""
    rec = RecordingPen()
    glyphs[","].draw(rec)
    out = pathops.Path()
    pen = out.getPen()
    for op, args in rec.value:
        getattr(pen, op)(*[(x, y + CAP - 120) for x, y in args])
    return pathops.simplify(out, fix_winding=True, clockwise=False)


def build_font(glyphs, x_height):
    order = [".notdef", "space"]
    charstrings, metrics, cmap = {}, {}, {}
    nd = T2CharStringPen(500, None)
    nd.moveTo((60, 0)); nd.lineTo((60, 700)); nd.lineTo((440, 700)); nd.lineTo((440, 0)); nd.closePath()
    charstrings[".notdef"] = nd.getCharString()
    metrics[".notdef"] = (500, 60)
    charstrings["space"] = T2CharStringPen(260, None).getCharString()
    metrics["space"] = (260, 0)
    cmap[32] = "space"

    for ch, path in glyphs.items():
        name = glyph_name(ch)
        moved, advance = placed(path, ch)
        write_svg(ch, moved, advance)
        pen = T2CharStringPen(advance, None)
        for op, args in moved:
            getattr(pen, op)(*[(round(x), round(y)) for x, y in args])
        charstrings[name] = pen.getCharString()
        metrics[name] = (advance, side_of(ch))
        order.append(name)
        cmap[ord(ch)] = name

    fb = FontBuilder(UPM, isTTF=False)
    fb.setupGlyphOrder(order)
    fb.setupCharacterMap(cmap)
    fb.setupCFF("Ridgecut-Regular", {"FullName": "Ridgecut"}, charstrings, {})
    fb.setupHorizontalMetrics(metrics)
    fb.setupHorizontalHeader(ascent=900, descent=-260)
    fb.setupNameTable({"familyName": "Ridgecut", "styleName": "Regular", "psName": "Ridgecut-Regular",
                       "version": "Version 1.0", "copyright": "Ridgecut (c) 2026 the Fly Me To The Moon team",
                       "licenseDescription": "Made for the game Fly Me To The Moon."})
    fb.setupOS2(sTypoAscender=900, sTypoDescender=-260, sTypoLineGap=0, usWinAscent=900, usWinDescent=260,
                sxHeight=int(x_height), sCapHeight=CAP, achVendID="FMTM")
    fb.setupPost()
    fb.save(OUT_FONT)
    print("wrote", os.path.normpath(OUT_FONT), "glyphs:", len(order) - 1, "| SVGs in", SVG_DIR)


def preview():
    """The font as plain black, and with an example 'material' (gradient, outline, drop shadow) like the game can add."""
    img = Image.new("RGB", (1500, 900), (238, 242, 246))
    d = ImageDraw.Draw(img)
    y = 20
    for size, text in [(110, "ROAAAR  RUN!"), (90, "CRACK  BRRR  GOT IT!"), (54, "The quick brown fox jumps over the lazy dog"),
                       (54, "0123456789  !?.,:;+-&%  LEVEL 1")]:
        d.text((40, y), text, font=ImageFont.truetype(OUT_FONT, size), fill=(10, 10, 14))
        y += int(size * 1.25)
    # material example
    font = ImageFont.truetype(OUT_FONT, 150)
    text, x0, y0 = "ROAAAR!", 60, y + 30
    w, h = 1400, 230
    mask = Image.new("L", (w, h), 0)
    ImageDraw.Draw(mask).text((20, 10), text, font=font, fill=255)
    shadow = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    shadow.putalpha(mask.filter(ImageFilter.GaussianBlur(6)).point(lambda v: v * 0.55))
    img.paste((20, 30, 60), (x0 + 8, y0 + 12), shadow)
    outline = mask.filter(ImageFilter.MaxFilter(17))
    img.paste((18, 32, 70), (x0, y0), outline)
    grad = Image.new("RGB", (w, h))
    gd = ImageDraw.Draw(grad)
    for yy in range(h):
        t = yy / h
        gd.line([(0, yy), (w, yy)], fill=(int(250 - 190 * t), int(253 - 120 * t), 255))
    img.paste(grad, (x0, y0), mask)
    img.save(os.path.join(HERE, "ridgecut_preview.png"))


def contact_sheet(gray, crops):
    """Each traced shape with the character it was assigned, to check the row order."""
    img = Image.new("RGB", (1400, 140 * ((len(crops) + 13) // 14)), "white")
    d = ImageDraw.Draw(img)
    for i, (ch, c) in enumerate(crops):
        x, y = (i % 14) * 100, (i // 14) * 140
        tile = Image.fromarray(gray[c["band_top"]:c["band_top"] + c["mask"].shape[0], c["x0"]:c["x1"]]).resize((80, 100))
        img.paste(tile, (x + 10, y + 30))
        d.text((x + 10, y + 5), repr(ch), fill="red")
    img.save(os.path.join(HERE, "ridgecut_crops.png"))


if __name__ == "__main__":
    main()
