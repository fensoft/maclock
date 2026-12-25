import json
import os
from pathlib import Path
import tempfile
import unittest

from scripts.soak_simulator import prepare_data, soak


class SoakTests(unittest.TestCase):
    def test_isolated_data(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp) / 'data'
            prepare_data(root)
            self.assertTrue((root / "clockface/macintosh/clockface.json").is_file())
            self.assertEqual((root / "vMac.ROM").read_bytes(), b"fixture")
            self.assertEqual((root / "disk1.dsk").read_bytes(), b"fixture")
            self.assertFalse((root / "disk2.dsk").exists())
            with self.assertRaises(FileExistsError):
                soak("never started", root, 1, 1)

    @unittest.skipUnless(os.getenv("MACLOCK_SIMULATOR"), "set MACLOCK_SIMULATOR")
    def test_short_soak(self):
        with tempfile.TemporaryDirectory() as tmp:
            output = Path(tmp) / "samples"
            summary = soak(os.environ["MACLOCK_SIMULATOR"], output, 2, 1)
            rows = [json.loads(row) for row in (output / "samples.jsonl").read_text().splitlines()]
            self.assertEqual(summary["successes"], 3)
            self.assertEqual(summary["failures"], 0)
            self.assertEqual(summary["restarts"], 0)
            self.assertEqual(len(rows), 3)
            for row in rows:
                self.assertEqual(row["metrics"]["target"], "desktop")
                if os.name == "posix":
                    self.assertGreater(row["metrics"]["hostRssBytes"], 0)
            self.assertEqual(json.loads((output / "summary.json").read_text()), summary)
