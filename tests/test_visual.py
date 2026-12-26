"""Framebuffer regressions: MACLOCK_SIMULATOR=/path/to/executable python -m unittest discover -s tests."""
import os
from pathlib import Path
import re
import hashlib
import sys
import subprocess
import tempfile
import unittest
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
from visual_fixtures import LANGUAGES, PAGES, capture

SIMULATOR = os.environ.get("MACLOCK_SIMULATOR")


class ManualLinks(unittest.TestCase):
    def test_all_current_configuration_pages_are_linked(self):
        for code in LANGUAGES:
            suffix = "" if code == "en" else "." + code
            prefix = "img/manual/" + ("" if code == "en" else code + "/")
            text = (ROOT / f"manual{suffix}.md").read_text(encoding="utf-8")
            for name in PAGES:
                with self.subTest(locale=code, page=name):
                    self.assertIn(f"]({prefix}{name}.png)", text)
            for retired in ("display", "face-details"):
                self.assertNotIn(f"]({prefix}{retired}.png)", text)

    def test_local_references(self):
        for suffix in ("", ".fr", ".es", ".de", ".it"):
            manual = ROOT / f"manual{suffix}.md"
            links = re.findall(r'\]\(([^)]+)\)|(?:src|href)="([^"]+)"', manual.read_text(encoding="utf-8"))
            self.assertTrue(links)
            for markdown, html in links:
                url = urlsplit(markdown or html)
                if not url.scheme and url.path:
                    with self.subTest(manual=manual.name, path=url.path):
                        self.assertTrue((ROOT / unquote(url.path)).is_file())


@unittest.skipUnless(SIMULATOR, "set MACLOCK_SIMULATOR to the desktop executable")
class Visual(unittest.TestCase):
    def read_frame(self, path):
        header = b"P6\n320 240\n255\n"
        data = path.read_bytes()
        self.assertEqual(data[:len(header)], header, path)
        pixels = data[len(header):]
        self.assertEqual(len(pixels), 320 * 240 * 3, path)
        rows = [pixels[i:i + 960] for i in range(0, len(pixels), 960)]
        self.assertFalse(any(b"".join(rows[:16])), path)
        self.assertFalse(any(b"".join(row[912:] for row in rows[16:])), path)
        return b"".join(row[:912] for row in rows[16:])

    def test_localized_settings_frames(self):
        with tempfile.TemporaryDirectory() as tmp:
            directory = Path(tmp)
            capture(SIMULATOR, directory, "manual")
            self.assertEqual(len(list(directory.glob("*.ppm"))), len(LANGUAGES) * len(PAGES))
            repeated = directory / "repeat"
            capture(SIMULATOR, repeated, "manual")
            for path in directory.glob("*.ppm"):
                self.assertEqual(hashlib.sha256(path.read_bytes()).digest(),
                                 hashlib.sha256((repeated / path.name).read_bytes()).digest(),
                                 f"Unstable manual frame: {path.name}")
            for page in PAGES.values():
                frames = {self.read_frame(directory / f"{language}-{page}.ppm")
                          for language in LANGUAGES.values()}
                self.assertGreater(len(frames), 1, f"untranslated page {page}")
                # Leave one white pixel between each title stripe and the frame.
                for frame in frames:
                    for y in range(14, 25):
                        white = b"\xff" * 3
                        stripe = (white if y % 2 else b"\x00" * 3) * 11
                        for x, expected in ((8, white + stripe), (284, stripe + white)):
                            offset = (y * 304 + x) * 3
                            self.assertEqual(frame[offset:offset + len(expected)], expected,
                                             f"Broken title stripes on page {page} at {x},{y}")

    def test_fault_fixtures_refuse_existing_profiles(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            data = root / "data"
            data.mkdir()
            (data / "vMac.ROM").write_bytes(b"fixture")
            (data / "disk1.dsk").write_bytes(b"fixture")
            for mode in ("sessions", "alerts", "rotary"):
                with self.subTest(mode=mode):
                    state = root / mode
                    state.mkdir()
                    marker = state / "keep"
                    marker.write_bytes(b"untouched")
                    result = subprocess.run([SIMULATOR, "--self-test", mode, "--touch-disconnected",
                                             "--data-dir", data, "--state-dir", state],
                                            timeout=20, capture_output=True)
                    self.assertEqual(result.returncode, 2)
                    self.assertEqual(list(state.iterdir()), [marker])
                    self.assertEqual(marker.read_bytes(), b"untouched")

    def test_emulator_repeated_short_rom_exit(self):
        with tempfile.TemporaryDirectory() as tmp:
            directory = Path(tmp)
            capture(SIMULATOR, directory, "sessions")
            for name in ("vMac.ROM", "disk1.dsk"):
                self.assertEqual((directory / "sessions-data" / name).read_bytes(), b"fixture")
            # rb+ opens a writable overlay copy of the disk, never of the ROM.
            overlay = directory / "sessions-state/littlefs"
            self.assertFalse((overlay / "vMac.ROM").exists())
            self.assertEqual((overlay / "disk1.dsk").read_bytes(), b"fixture")

    def test_alert_pcm_after_cancelled_archive(self):
        with tempfile.TemporaryDirectory() as tmp:
            capture(SIMULATOR, Path(tmp), "alerts")
            self.assertFalse((Path(tmp) / "alerts-state/littlefs/.maclock-restore").exists())

    def test_frames(self):
        with tempfile.TemporaryDirectory() as tmp:
            directory = Path(tmp)
            capture(SIMULATOR, directory, "visual")
            capture(SIMULATOR, directory, "legacy")
            frames = {p.stem: self.read_frame(p) for p in directory.glob("*.ppm")}

        for key in ("timer", "pomodoro", "month", "arcade", "pixel", "terminal", "parody", "diagnostic"):
            self.assertIn("plus-" + key, frames.keys())
        for key in ("home", "rss", "agenda", "inbox", "forecast", "countdown"):
            self.assertNotIn("plus-" + key, frames.keys())
        self.assertNotEqual(frames["shortcuts"], frames["plus-timer"])
        plus = [frame for name, frame in frames.items() if name.startswith("plus-")]
        self.assertGreaterEqual(len(plus), 8)
        self.assertEqual(len(set(plus)), len(plus), "repeated or blank Maclock Plus page")

        # Physical rotation 3: active area x=0..303, y=16..239. The entire
        # remaining framebuffer, including both borders, must stay black.
        expected = bytearray(304 * 224 * 3)
        red, green, blue, white = (bytes.fromhex(c) for c in ("ff0000", "00ff00", "0000ff", "ffffff"))
        expected[:6] = red + green
        expected[912:918] = blue + white
        expected[3648:3651] = green
        expected[-9:] = red + green + blue
        self.assertEqual(hashlib.sha256(frames["tft"]).digest(), hashlib.sha256(expected).digest())

        # Memory failures must render an error, then the same known-good
        # face must reload in this process without retaining stale layers.
        for key in ("oom-storage", "oom-variant"):
            self.assertGreater(len(set(frames[key])), 1)
            self.assertNotEqual(frames[key], frames["oom-recovered"])
        self.assertEqual(frames["oom-reference"], frames["oom-recovered"])

        def crop(name, x, y, width, height):
            data = frames[name]
            return b"".join(data[i:i + width * 3] for i in range(
                (y * 304 + x) * 3, ((y + height) * 304 + x) * 3, 912))

        # A complete trip through the diagnostic swatches must not repaint
        # the shared title or navigation (including the next app's title).
        for i, color in enumerate((red, green, blue, white, b"\0" * 3)):
            with self.subTest(swatch=i):
                frame = f"rgb-{i}"
                self.assertEqual(crop(frame, 26, 66, 12, 12), color * 144)
                self.assertTrue(crop(frame, 0, 0, 304, 49) == crop("plus-diagnostic", 0, 0, 304, 49))
                self.assertTrue(crop(frame, 0, 143, 304, 81) == crop("plus-diagnostic", 0, 143, 304, 81))
        self.assertTrue(frames["timer-after-rgb"] == frames["plus-timer"], "title lost after RGB")
        self.assertTrue(crop("plus-terminal", 0, 0, 304, 20) == crop("german", 0, 0, 304, 20),
                        "app menu doesn't match the localized Macintosh menu")
        # Both captions use the same Chicago baseline. Their white backing
        # covers all six stripes, including the one below the letters.
        for name, center, top in (("macintosh", 141, 43), ("plus-pomodoro", 151, 26)):
            with self.subTest(caption=name):
                ink = [y for y in range(1, 18)
                       if crop(name, center - 30, top + y, 60, 1) != white * 60]
                self.assertEqual(ink, list(range(4, 13)))

        # Compare the visible gaps between the stripes and the first/last
        # ink columns, including the Chicago font's side bearings.
        def caption_gaps(name, top):
            columns = "".join(" " if crop(name, x, top + 3, 1, 14) == white * 14 else "#"
                              for x in range(44, 260))
            gaps = re.findall(" {3,}", columns)
            self.assertGreaterEqual(len(gaps), 2, name)
            return len(gaps[0]), len(gaps[-1])

        reference_gaps = caption_gaps("macintosh", 43)
        # Match the stock Macintosh window from its top rule to its
        # separator. Only the center stretches to fit the wider app window.
        for name in frames:
            if name.startswith("plus-"):
                with self.subTest(window=name):
                    self.assertEqual(caption_gaps(name, 26), reference_gaps)
                    # Descenders may reach the last stripe, but it must not
                    # run uninterrupted through the title.
                    self.assertIn(white, crop(name, 121, 40, 60, 1))
                    for x, reference in ((6, 21), (268, 253)):
                        self.assertTrue(crop(name, x, 26, 30, 19) ==
                                        crop("macintosh", reference, 43, 30, 19),
                                        f"Incorrect title bar at x={x}")
        self.assertEqual(crop("plus-terminal", 26, 66, 12, 12), b"\0" * (12 * 12 * 3))
        self.assertEqual(crop("plus-terminal", 120, 182, 64, 5), white * (64 * 5))

        # The frozen date is Wednesday, 23 September 2026. Check the
        # actual ink against the black boxes, not the LVGL font bounds.
        def check_calendar_box(column, first, last):
            x = 23 + column * 37
            rows = [y for y in range(first, last)
                    if crop("plus-month", x + 1, y, 1, 1) == b"\0" * 3]
            self.assertTrue(rows)
            ink = [y for y in rows if white in crop("plus-month", x + 3, y, 29, 1)]
            self.assertTrue(ink)
            self.assertGreater(ink[0], rows[0])
            self.assertEqual(ink[0] - rows[0], rows[-1] - ink[-1])

        for column in range(7):
            with self.subTest(weekday=column):
                check_calendar_box(column, 46, 65)
        check_calendar_box(2, 98, 119)

        faces = {p.parent.name for p in (ROOT / "data/clockface").glob("*/clockface.json")}
        self.assertEqual(len({frames[name] for name in faces}), len(faces))
        self.assertNotEqual(frames["studio-start"], frames["studio-moved"])
        for name in faces | {"bounce", "stars", "studio-start", "studio-moved"}:
            with self.subTest(name=name):
                region = crop(name, 30, 32, 244, 160)
                self.assertNotEqual(region, region[:3] * (244 * 160))

        # Fixed, non-animated central artwork and labels. Do not fingerprint
        # whole frames: module reveals and screensaver positions can move.
        for name, reference in {
            "boot": "ab4045510bcc0a32", "legacy": "0b0baafa341ce6c9",
            "loading": "eb27ea500200c947", "macintosh": "a72eacec2546e2a9",
            "german": "c296e57a2222b105", "mqtt": "7977b5eabfabcb87",
            "alarm": "adc712ab8908ad6a",
        }.items():
            with self.subTest(name=name):
                digest = hashlib.sha256(crop(name, 80, 67, 144, 78)).hexdigest()
                self.assertEqual(digest[:16], reference)
        self.assertTrue(frames["return"] == frames["macintosh"], "stale face after cycling")
        self.assertTrue(frames["restored"] == frames["german"], "MQTT dismissal left stale pixels")
        self.assertGreater(sum(frames["night"]), 0)
        self.assertLess(sum(frames["night"]), sum(frames["day"]) // 2)
