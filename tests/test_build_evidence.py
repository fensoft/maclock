import gzip
import hashlib
from pathlib import Path
import tempfile
import unittest

from scripts import build_evidence as evidence


def header(body):
    data = gzip.compress(body, mtime=0)
    values = ", ".join(f"0x{byte:02x}" for byte in data)
    return (f"// Web source SHA-256: {'d' * 64}\n"
            f"// Original HTML: {len(body)} bytes; gzip: {len(data)} bytes.\n"
            f'static constexpr char kControlPanelETag[] = R"(W/"{hashlib.sha256(data).hexdigest()}")";\n'
            f"static const uint8_t kControlPanelPageGzip[] PROGMEM = {{ {values}, }};\n").encode()


class BuildEvidenceTests(unittest.TestCase):
    def test_comparison_checks_actual_embedded_bytes(self):
        with tempfile.TemporaryDirectory() as work:
            clean = Path(work) / "clean.h"
            actual = Path(work) / "actual.h"
            clean.write_bytes(header(b"panel"))
            actual.write_bytes(clean.read_bytes())
            stats = evidence.compare_headers(clean, actual)
            self.assertEqual(stats["htmlSha256"], hashlib.sha256(b"panel").hexdigest())
            self.assertEqual(stats["htmlBytes"], 5)
            actual.write_bytes(header(b"other"))
            with self.assertRaises(ValueError):
                evidence.compare_headers(clean, actual)
            actual.write_bytes(clean.read_bytes().replace(b"0x1f", b"0x1a"))
            clean.write_bytes(actual.read_bytes())
            with self.assertRaises(ValueError):
                evidence.compare_headers(clean, actual)

    def test_platformio_preserves_nested_versions_not_machine_paths(self):
        listing = """Platform espressif32 @ 55.3.35 (required: https://example.invalid)
├── framework-arduinoespressif32 @ 3.3.5 (required: /private/somewhere)
│   └── Adafruit Unified Sensor @ 1.2.0
└── toolchain-xtensa-esp-elf @ 14.2.0+20251107
"""
        self.assertEqual(evidence.platform_packages(listing), {
            "espressif32": "55.3.35", "framework-arduinoespressif32": "3.3.5",
            "Adafruit Unified Sensor": "1.2.0", "toolchain-xtensa-esp-elf": "14.2.0+20251107",
        })
        ascii_tree = listing.replace("├──", "|--").replace("└──", "+--").replace("│", "|")
        self.assertEqual(evidence.platform_packages(ascii_tree), evidence.platform_packages(listing))
        with self.assertRaises(ValueError):
            evidence.platform_packages("dependency resolution failed")
