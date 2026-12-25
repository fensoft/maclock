"""Release comparison is metadata only; no firmware or user files are required."""
from copy import deepcopy
import unittest

from scripts import package_release as package
from scripts import release_report


def asset(name, size, digest="a"):
    return {"path": "/" + name, "size": size, "sha256": digest * 64}


def manifest():
    return dict(schema=1, board=package.BOARD_ID, version="1.8.1",
                firmware={"size": 1250, "sha256": "1" * 64},
                assets={"size": 510, "files": [asset("shared.png", 9),
                                               asset("old.png", 5), asset("same.png", 3)]})


class ReleaseReportTests(unittest.TestCase):
    def test_compare_versions_and_equal_size_edits(self):
        old = manifest()
        new = deepcopy(old)
        new["version"] = "1.8.2"
        new["firmware"].update(size=1200, sha256="2" * 64)
        new["assets"].update(size=513, files=[asset("same.png", 3), asset("new.png", 7),
                                              asset("shared.png", 9, "b")])
        report = release_report.compare(new, old)
        self.assertEqual(report["otaFreeBytes"], package.MAX_FIRMWARE_SIZE - 1200)
        self.assertEqual(report["delta"]["firmwareBytes"], -50)
        self.assertTrue(report["delta"]["firmwareChanged"])
        self.assertEqual(report["delta"]["archiveBytes"], 3)
        self.assertEqual(report["delta"]["unpackedBytes"], 2)
        self.assertEqual(report["added"], ["/new.png"])
        self.assertEqual(report["modified"], ["/shared.png"])
        self.assertEqual(report["removed"], ["/old.png"])
        self.assertIn("-50", release_report.markdown(report))

    def test_initial_release_never_invents_a_baseline(self):
        report = release_report.compare(manifest())
        self.assertIsNone(report["delta"])
        self.assertEqual(report["assetCount"], 3)
        self.assertIn("No baseline", release_report.markdown(report))

    def test_same_version_rebuild_is_compared_by_digest(self):
        old = manifest()
        new = deepcopy(old)
        new["firmware"]["sha256"] = "2" * 64
        report = release_report.compare(new, old)
        self.assertEqual(report["delta"]["firmwareBytes"], 0)
        self.assertTrue(report["delta"]["firmwareChanged"])
        self.assertEqual(report["modified"], [])

    def test_invalid_or_incompatible_metadata_is_rejected(self):
        for field, value in (("version", "1.0.0\\n# markdown"), ("board", "other"), ("schema", 3)):
            with self.assertRaises(ValueError):
                release_report.compare(manifest(), {**manifest(), field: value})
        for item in (asset("disk1.dsk", 1), asset("same.png", 2), asset("a.png", -1)):
            bad = manifest()
            bad["assets"]["files"].append(item)
            with self.assertRaises(ValueError):
                release_report.compare(bad)
        bad = manifest()
        bad["firmware"]["size"] = package.MAX_FIRMWARE_SIZE + 1
        with self.assertRaises(ValueError):
            release_report.compare(bad)
