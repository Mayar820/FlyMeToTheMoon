"""
Builds the game's font, Frostmoon, by tracing the team's specimen sheet (specimen.webp) into vector outlines.

Run:   python trace_specimen.py        (needs: pip install fonttools skia-pathops potracer pillow numpy scipy)
Makes: "fly me to the moon/assets/fonts/Frostmoon.otf" and frostmoon_preview.png / frostmoon_crops.png here.

To change a letter: edit specimen.webp (keep the same row order and spacing) and run again.
Rows in the specimen, top to bottom, must match ROWS below.
"""

import os

import numpy as np
import pathops
import potrace
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.recordingPen import RecordingPen
from fontTools.pens.t2CharStringPen import T2CharStringPen
from PIL import Image, ImageDraw, ImageFont
from scipy import ndimage

HERE = os.path.dirname(os.path.abspath(__file__))
SPECIMEN = os.path.join(HERE, "specimen.webp")
OUT_FONT = os.path.join(HERE, "..", "..", "fly me to the moon", "assets", "fonts", "Frostmoon.otf")

ROWS = ["ABCDEFGHIJKLM", "NOPQRSTUVWXYZ", "abcdefghijklm", "nopqrstuvwxyz", "0123456789", None]   # None = punctuation row
UPM, CAP = 1000, 700
BODY = {}                       # character -> (left, right) of its main body in font units
SWASH_ROOM = 0.45               # how much of a swash may reach past the side bearing (0 = none, 1 = all)
UPSCALE = 4                     # trace at 4x so the curves come out smooth
SIDE_CAPS, SIDE_LOWER = 46, 34  # space on each side of a letter, in font units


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
    """Connected pieces in one row, grouped into characters by overlapping x ranges (so a star dot joins its i)."""
    y0, y1 = band
    lab, n = ndimage.label(ink[y0:y1])
    pieces = []
    for i, sl in enumerate(ndimage.find_objects(lab), start=1):
        area = int((lab[sl] == i).sum())
        pieces.append({"x0": sl[1].start, "x1": sl[1].stop, "area": area, "id": i})
    big_limit = 0.15 * max(p["area"] for p in pieces)
    big = sorted([p for p in pieces if p["area"] >= big_limit], key=lambda p: p["x0"])
    small = [p for p in pieces if p["area"] < big_limit]
    # Small pieces (star dots, punctuation dots) join the big piece they overlap most; otherwise they group together
    merged = [[b["x0"], b["x1"], [b["id"]]] for b in big]
    for p in sorted(small, key=lambda p: p["x0"]):
        best, best_overlap = None, 0
        for m in merged:
            overlap = min(m[1], p["x1"]) - max(m[0], p["x0"])
            if overlap > best_overlap:
                best, best_overlap = m, overlap
        if best is not None and best_overlap > 0.3 * (p["x1"] - p["x0"]):
            best[2].append(p["id"])
        else:
            merged.append([p["x0"], p["x1"], [p["id"]]])
    merged.sort()
    joined = []   # stacked shapes in the same column (the two dots of a colon) become one character
    for m in merged:
        if joined:
            prev = joined[-1]
            overlap = min(prev[1], m[1]) - max(prev[0], m[0])
            if overlap > 0.5 * min(prev[1] - prev[0], m[1] - m[0]):
                prev[1] = max(prev[1], m[1])
                prev[2] += m[2]
                continue
        joined.append(m)
    merged = joined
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
    bitmap = potrace.Bitmap(np.array(big) >= 128)   # potracer fills the values below 0.5 (dark = ink)
    plist = bitmap.trace(turdsize=12, alphamax=1.0, opticurve=True, opttolerance=0.25)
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


def main():
    gray = np.array(Image.open(SPECIMEN).convert("L"))
    ink = gray < 128
    bands = find_bands(ink)
    assert len(bands) == len(ROWS), "expected %d rows, found %d" % (len(ROWS), len(bands))
    rows = [glyph_clusters(ink, b) for b in bands]

    punct = "!?.,:–’"
    if len(rows[5]) == 8:
        punct = "!?.,;:–’"
    for i, chars in enumerate(ROWS[:5]):
        assert len(rows[i]) == len(chars), "row %d: %d shapes for %d characters" % (i, len(rows[i]), len(chars))

    assert len(rows[5]) == len(punct), "punctuation row has %d shapes" % len(rows[5])
    row_chars = ROWS[:5] + [punct]

    # Baseline of each row = the most common bottom edge (letters that dip below it are the minority)
    baselines = [float(np.median([c["bottom"] for c in r])) for r in rows]
    baselines[5] = rows[5][row_chars[5].index(".")]["bottom"]
    cap_px = np.median([baselines[0] - c["top"] for c in rows[0]])
    scale = CAP / cap_px
    x_height = float(np.median([baselines[3] - c["top"] for c, ch in zip(rows[3], ROWS[3]) if ch in "nouvwxz"]) * scale)

    glyphs, crops = {}, {}
    x_px = x_height / scale
    for r, (row, chars) in enumerate(zip(rows, row_chars)):
        for cluster, ch in zip(row, chars):
            path = to_font_units(trace(gray, cluster), baselines[r], scale, cluster["x0"])
            glyphs[ch] = path
            crops[ch] = cluster
            # The letter's "body": ink columns in the middle band, ignoring swashes and tails that sweep out
            height_px = cap_px if (ch.isupper() or ch.isdigit()) else x_px
            lo = int(baselines[r] - 0.78 * height_px) - cluster["band_top"]
            hi = int(baselines[r] - 0.22 * height_px) - cluster["band_top"]
            cols = np.where(cluster["mask"][max(lo, 0):max(hi, 1)].any(axis=0))[0] if ch.isalnum() else []
            if len(cols):
                BODY[ch] = ((cols[0] - cluster["x0"]) * scale, (cols[-1] + 1 - cluster["x0"]) * scale)
    glyphs["-"] = glyphs["–"]
    glyphs["'"] = glyphs["’"]
    glyphs[";"] = glyphs.get(";") or combine(glyphs["."], glyphs[","], x_height)
    glyphs["/"] = slash(glyphs)

    build_font(glyphs, x_height)
    preview()
    contact_sheet(gray, list(crops.items()))


def combine(dot, comma, x_height):
    """Semicolon from the comma plus a raised period."""
    rec = RecordingPen()
    dot.draw(rec)
    out = pathops.Path()
    comma.draw(out.getPen())
    pen = out.getPen()
    for op, args in rec.value:
        getattr(pen, op)(*[(x, y + x_height * 0.62) for x, y in args])
    return pathops.simplify(out, fix_winding=True, clockwise=False)


def slash(glyphs):
    """The specimen has no slash, so make one with the same tapered, slightly curved feel as its strokes."""
    p = pathops.Path()
    pen = p.getPen()
    pen.moveTo((300, 760))
    pen.curveTo((250, 520), (130, 220), (40, -60))
    pen.lineTo((10, -80))
    pen.curveTo((100, 220), (215, 520), (262, 780))
    pen.closePath()
    return pathops.simplify(p, fix_winding=True, clockwise=False)


GLYPH_NAMES = {" ": "space", "!": "exclam", "?": "question", ".": "period", ",": "comma", ":": "colon", ";": "semicolon",
               "-": "hyphen", "–": "endash", "'": "quotesingle", "’": "quoteright", "/": "slash"}


def glyph_name(ch):
    if ch in GLYPH_NAMES:
        return GLYPH_NAMES[ch]
    if ch.isdigit():
        return ["zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"][int(ch)]
    return ch if ch.isupper() else ch + ".lc" if False else ch


def build_font(glyphs, x_height):
    order = [".notdef", "space"]
    charstrings, metrics, cmap = {}, {}, {}
    nd = T2CharStringPen(500, None)
    nd.moveTo((60, 0)); nd.lineTo((60, 700)); nd.lineTo((440, 700)); nd.lineTo((440, 0)); nd.closePath()
    charstrings[".notdef"] = nd.getCharString()
    metrics[".notdef"] = (500, 60)
    sp = T2CharStringPen(250, None)
    charstrings["space"] = sp.getCharString()
    metrics["space"] = (250, 0)
    cmap[32] = "space"

    for ch, path in glyphs.items():
        name = glyph_name(ch)
        if name in charstrings:
            cmap[ord(ch)] = name
            continue
        xmin, ymin, xmax, ymax = path.bounds
        side = SIDE_CAPS if (ch.isupper() or ch.isdigit()) else SIDE_LOWER
        if not ch.isalnum():
            side = 40
        left, right = xmin, xmax
        if ch in BODY:   # space by the body; long swashes may tuck under the neighbouring letter
            left = xmin + SWASH_ROOM * max(0.0, BODY[ch][0] - xmin)
            right = xmax - SWASH_ROOM * max(0.0, xmax - BODY[ch][1])
        dx = side - left
        advance = int(round(right - left + 2 * side))
        pen = T2CharStringPen(advance, None)
        rec = RecordingPen()
        path.draw(rec)
        for op, args in rec.value:
            getattr(pen, op)(*[(round(x + dx), round(y)) for x, y in args])
        charstrings[name] = pen.getCharString()
        metrics[name] = (advance, int(round(side)))
        order.append(name)
        cmap[ord(ch)] = name

    fb = FontBuilder(UPM, isTTF=False)
    fb.setupGlyphOrder(order)
    fb.setupCharacterMap(cmap)
    fb.setupCFF("Frostmoon-Regular", {"FullName": "Frostmoon"}, charstrings, {})
    fb.setupHorizontalMetrics(metrics)
    fb.setupHorizontalHeader(ascent=900, descent=-260)
    fb.setupNameTable({"familyName": "Frostmoon", "styleName": "Regular", "psName": "Frostmoon-Regular",
                       "version": "Version 1.0", "copyright": "Frostmoon (c) 2026 the Fly Me To The Moon team",
                       "licenseDescription": "Made for the game Fly Me To The Moon."})
    fb.setupOS2(sTypoAscender=900, sTypoDescender=-260, sTypoLineGap=0, usWinAscent=900, usWinDescent=260,
                sxHeight=int(x_height), sCapHeight=CAP, achVendID="FMTM")
    fb.setupPost()
    fb.save(OUT_FONT)
    print("wrote", os.path.normpath(OUT_FONT), "glyphs:", len(order) - 1)


def preview():
    lines = [(96, "FLY ME TO THE MOON"), (44, "TINY WORLD, BIG PROBLEMS"), (44, "Ahmed Gobba  Aseel Reda  Mayar Mohamed"),
             (40, "LEVEL 1 - CRASH SITE    2 / 3 PARTS"), (40, "START   CREDITS   QUIT   HOW TO PLAY"),
             (36, "Find the 3 lost ship parts!  Push / pull?  0123456789")]
    img = Image.new("RGB", (1500, 640), (32, 37, 53))
    d = ImageDraw.Draw(img)
    y = 24
    for size, text in lines:
        d.text((40, y), text, font=ImageFont.truetype(OUT_FONT, size), fill=(246, 248, 248))
        y += int(size * 1.5)
    img.save(os.path.join(HERE, "frostmoon_preview.png"))


def contact_sheet(gray, crops):
    """Each traced shape with the character it was assigned, to check the row order."""
    img = Image.new("RGB", (1400, 140 * ((len(crops) + 13) // 14)), "white")
    d = ImageDraw.Draw(img)
    for i, (ch, c) in enumerate(crops):
        x, y = (i % 14) * 100, (i // 14) * 140
        tile = Image.fromarray(gray[c["band_top"]:c["band_top"] + c["mask"].shape[0], c["x0"]:c["x1"]]).resize((80, 100))
        img.paste(tile, (x + 10, y + 30))
        d.text((x + 10, y + 5), repr(ch), fill="red")
    img.save(os.path.join(HERE, "frostmoon_crops.png"))


if __name__ == "__main__":
    main()
