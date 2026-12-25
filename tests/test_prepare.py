import hashlib
from pathlib import Path
import subprocess
import tarfile
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
NAME = "minivmac-36.04.src.tgz"


class PrepareTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        (self.root / "patches").mkdir()
        (self.root / "src").mkdir()
        original = self.root / "minivmac/src"
        original.mkdir(parents=True)
        (original / "MINEM68K.c").write_text("before\n")
        self.archive = self.root / NAME
        with tarfile.open(self.archive, "w:gz") as tar:
            tar.add(original.parent, arcname="minivmac")
        digest = hashlib.sha256(self.archive.read_bytes()).hexdigest()
        self.script = self.root / "prepare.sh"
        self.script.write_text((ROOT / "prepare.sh").read_text().replace(
            "9b7343cec87723177a203e69ad3baf20f49b4e8f03619e366c4bf2705167dfa4", digest))
        self.output = self.root / "src/minivmac"
        self.patch = self.root / "patches/first.patch"
        self.patch.write_text("--- src/minivmac/src/MINEM68K.c\n+++ src/minivmac/src/MINEM68K.c\n"
                              "@@ -1 +1 @@\n-before\n+after\n")

    def prepare(self):
        return subprocess.run(["bash", self.script], cwd=self.root / "patches",
                              capture_output=True, text=True)

    def test_patch_once_then_detect_change(self):
        for _ in range(2):
            run = self.prepare()
            self.assertEqual(run.returncode, 0, run.stderr)
        self.patch.write_text("changed")
        self.assertNotEqual(self.prepare().returncode, 0)
        self.assertEqual((self.output / "src/MINEM68K.c").read_text(), "after\n")

    def test_reject_bad_bytes_without_extracting(self):
        with self.archive.open("ab") as archive:
            archive.write(b"more")
        self.assertNotEqual(self.prepare().returncode, 0)
        self.assertFalse(self.output.exists())

    def test_failed_patch_does_not_publish_tree(self):
        self.patch.write_text("invalid")
        self.assertNotEqual(self.prepare().returncode, 0)
        self.assertFalse(self.output.exists())
