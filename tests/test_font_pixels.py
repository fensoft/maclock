import hashlib
import unittest
from scripts.compact_fonts import FONTS, compact, decode


class FontPixels(unittest.TestCase):
    def test_all_original_bitmaps_still_resolve(self):
        # Pixel hashes from the original 1bpp tables, in descriptor order.
        expected = {24: "191ce77667", 48: "0f50f2ecc7", 64: "a5ccdac546",
                    80: "a58d63a45a", 96: "582419e0a1"}
        for size, digest in expected.items():
            source = (FONTS / f"lv_font_seven_segment_{size}.c").read_text()
            bitmap, glyphs = decode(source)
            self.assertEqual(len(glyphs), 140)
            self.assertEqual(hashlib.sha256(b"".join(glyphs)).hexdigest()[:10], digest)
            self.assertEqual(len(bitmap), sum(map(len, set(glyphs))))
            self.assertEqual(compact(source), (source, 0))
