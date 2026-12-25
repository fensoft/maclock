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

    def test_application_owns_view_state_without_service_macros(self):
        private = ROOT / "src/ui"
        context = (ROOT / "include/ui/view_context.h").read_text()
        self.assertNotIn("#define ", context)
        self.assertIn("UiContext ui_", (ROOT / "include/maclock_app.h").read_text())
        for unit in private.glob("*.cpp"):
            self.assertNotIn("active_app", unit.read_text(), unit.name)
