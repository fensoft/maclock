import unittest

from scripts.firmware_memory import report


class FirmwareMemoryTests(unittest.TestCase):
    sizes = """.dram0.bss 24 256
.dram0.data 16 512
.flash.rodata 256 1024
.dram0.dummy 200 256
.debug_info 100000 0"""
    link_map = """.dram0.bss 0x100 0x18
.dram0.data 0x200 0x10
.flash.rodata
            0x400 0x100
 .dram0.data 0x400 0xff"""
    symbols = """00000256 00000008 b first
00000256 00000008 b alias
00000268 00000012 b last
00000276 00000012 b outside
00001024 00000080 d panel | data
00000512 00000016 D initialized
00000000 00090000 n debug"""

    def test_ranges_and_aliases(self):
        result = report(self.sizes, self.link_map, self.symbols)
        self.assertIn("**40 bytes**", result)
        self.assertLess(result.index("last"), result.index("first"))
        self.assertIn(r"panel \| data", result)
        self.assertIn("initialized", result)
        for word in ("outside", "alias", "debug", "dummy"):
            self.assertNotIn(word, result)
        self.assertNotIn("first", report(self.sizes, self.link_map, self.symbols, top=1))

    def test_empty_or_wrong_build(self):
        for sizes, link_map, symbols in [
            ("", self.link_map, self.symbols),
            (self.sizes, self.link_map.replace("0x100 ", "0x101 "), self.symbols),
            (self.sizes, self.link_map.replace("0x18", "0x19"), self.symbols),
            (self.sizes, self.link_map, ""),
        ]:
            with self.assertRaises(ValueError):
                report(sizes, link_map, symbols)
