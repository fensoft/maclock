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

    def test_mqtt_units_do_not_depend_on_an_active_service(self):
        cmake = (ROOT / "CMakeLists.txt").read_text().split("include(CTest)")[0]
        for unit in (ROOT / "src").glob("mqtt_*.cpp"):
            source = unit.read_text()
            self.assertEqual(cmake.count("src/" + unit.name), 1)
            self.assertNotIn("MACLOCK_MQTT_COMBINED_SOURCE", source, unit.name)
            self.assertNotIn("active_mqtt_service", source, unit.name)
            self.assertNotRegex(source, r'#include ".*\.cpp"')

    def test_application_owns_view_state_without_service_macros(self):
        private = ROOT / "src/ui"
        context = (ROOT / "include/ui/view_context.h").read_text()
        self.assertNotIn("#define ", context)
        # The 29 KiB view graph must not consume internal static RAM on the
        # ESP32, but the application must still own its full lifetime.
        owner = (ROOT / "include/maclock_app.h").read_text()
        self.assertIn("std::unique_ptr<UiContext>", owner)
        self.assertNotIn("UiContext ui_;", owner)
        for unit in private.glob("*.cpp"):
            self.assertNotIn("active_app", unit.read_text(), unit.name)

    def check_service_units(self, prefix):
        cmake = (ROOT / "CMakeLists.txt").read_text().split("include(CTest)")[0]
        for unit in sorted((ROOT / "src").glob(prefix + "*.cpp")):
            source = unit.read_text()
            self.assertNotRegex(source, r'#include ".*\.cpp"', unit.name)
            self.assertNotIn("COMBINED_SOURCE", source, unit.name)
            self.assertEqual(cmake.count("src/" + unit.name), 1, unit.name)

    def test_archive_units(self):
        self.check_service_units("configuration_archive")

    def test_update_units(self):
        self.check_service_units("update_")

    def check_contexts(self, patterns, forbidden):
        for pattern in patterns:
            units = list(ROOT.glob(pattern))
            self.assertTrue(units, pattern)
            for unit in units:
                source = unit.read_text()
                for marker in forbidden:
                    self.assertFalse(marker in source, f"{unit.name}: {marker}")

    def test_editor_contexts(self):
        self.check_contexts(
            ["src/alarm_*.cpp", "include/alarm_ui_internal.h", "src/timer_ui.cpp", "src/datetime_ui.cpp"],
            ["active_alarm_service", "active_timer_service", "active_datetime_editor", "#define g_"])

    def test_panel_contexts(self):
        self.check_contexts(
            ["src/control_panel_*.cpp", "include/control_panel_internal.h", "src/control_panel_runtime.inc"],
            ["active_control_panel", "#define g_"])

    def test_view_callbacks(self):
        self.check_contexts(
            ["src/ui/*.cpp", "src/ui/view_actions.h", "src/maclock_app.cpp",
             "include/ui/view_context.h", "desktop/src/visual_fixtures.h"],
            ["UiContext::current()", "UiContext *bound_", "ui_.bind()"])

    def test_preview_contexts(self):
        self.check_contexts(
            ["src/audio_service.cpp", "src/sound_selector.cpp", "include/sound_selector.h"],
            ["g_preview_audio", "g_preview_callback", "setPreviewCallback"])
