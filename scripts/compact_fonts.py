"""Losslessly intern identical glyphs in lv_font_conv's plain 1bpp output.

Run after regenerating the seven-segment fonts. The editor exposes all Latin-1
codepoints, so even glyphs unused in bundled projects must remain addressable.
"""
import argparse
from pathlib import Path
import re

FONTS = Path(__file__).resolve().parents[1] / "src"
TABLE = re.compile(r"(glyph_bitmap\[\] = \{)(.*?)(\n\};)", re.S)
GLYPH = re.compile(r"\.bitmap_index = (\d+), \.adv_w = \d+, \.box_w = (\d+), \.box_h = (\d+)")


def decode(source):
    table = TABLE.search(source)
    if not table or ".bpp = 1," not in source or ".bitmap_format = 0," not in source:
        raise ValueError("Expected uncompressed 1bpp LVGL font")
    body = re.sub(r"/\*.*?\*/", "", table[2], flags=re.S)
    bitmap = bytes(int(x.strip(), 16) for x in body.split(",") if x.strip())
    glyphs = []
    for offset, width, height in GLYPH.findall(source):
        start = int(offset)
        length = (int(width) * int(height) + 7) // 8
        if start + length > len(bitmap):
            raise ValueError("Truncated glyph")
        glyphs.append(bitmap[start:start + length])
    if len(glyphs) < 2:
        raise ValueError("Missing descriptors")
    return bitmap, glyphs


def compact(source):
    old, glyphs = decode(source)
    offsets = {}
    data = bytearray()
    for glyph in glyphs:
        if glyph not in offsets:
            offsets[glyph] = len(data)
            data.extend(glyph)
    if len(data) >= len(old):
        return source, 0
    indices = iter(offsets[x] for x in glyphs)

    def descriptor(match):
        return match[0].replace(match[1], str(next(indices)), 1)

    # Keep the original annotations and line wrapping for the retained
    # glyphs, so regeneration diffs show only removed duplicate bytes.
    blocks = re.split(r"(?=    /\* U\+)", TABLE.search(source)[2])[1:]
    if len(blocks) != len(glyphs) - 1:
        raise ValueError("Unexpected lv_font_conv layout")
    body = ["    /* Shared glyph bitmaps: scripts/compact_fonts.py */"]
    first = {}
    for block, glyph in zip(blocks, glyphs[1:]):
        if glyph in first:
            body.append(block.split("*/", 1)[0] + "shares " + first[glyph] + " */")
        else:
            body.append(block.rstrip())
            first[glyph] = block.split()[1]
        body.append("")
    result = TABLE.sub(lambda m: m[1] + "\n" + "\n".join(body) + m[3], source)
    result = GLYPH.sub(descriptor, result)
    if decode(result)[1] != glyphs:
        raise ValueError("Changed glyph pixels")
    return result, len(old) - len(data)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    for path in sorted(FONTS.glob("lv_font_seven_segment_*.c")):
        result, saving = compact(path.read_text())
        print(f"{path.name}: {saving} duplicate bitmap bytes")
        if args.write and saving:
            path.write_text(result)
