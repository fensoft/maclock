"""Both build systems must own the same UI translation units."""
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]


class UiSources(unittest.TestCase):
    def test_ui_compiles_once(self):
        app = (ROOT / "src/maclock_app.cpp").read_text()
        cmake = (ROOT / "CMakeLists.txt").read_text()
        views = sorted((ROOT / "src/ui").glob("*.cpp"))
        self.assertGreaterEqual(len(views), 18)
        for unit in views:
            self.assertNotIn(f'#include "ui/{unit.name}"', app)
            self.assertEqual(cmake.count("src/ui/" + unit.name), 1)
            self.assertFalse(unit.read_text().startswith("#ifdef MACLOCK_COMBINED_SOURCE"))
