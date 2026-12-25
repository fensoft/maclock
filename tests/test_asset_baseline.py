"""The firmware must not claim ownership of a user's local project edits."""
import hashlib
from pathlib import Path
import runpy
import shutil
import subprocess
import tempfile
import unittest


class AssetBaseline(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)
        repo = Path(__file__).resolve().parents[1]
        (self.root / "scripts").mkdir()
        for name in ("scripts/package_release.py", "partitions.csv"):
            shutil.copyfile(repo / name, self.root / name)

    def git(self, *args):
        subprocess.run(["git", "-c", "user.name=Fixture", "-c", "user.email=fixture@example.invalid",
                        "-c", "commit.gpgSign=false", *args], cwd=self.root, check=True,
                       stdout=subprocess.PIPE, stderr=subprocess.PIPE)

    def generate(self):
        class Build:
            def subst(_, key):
                return str(self.root if key == "$PROJECT_DIR" else self.root / "build")

        script = Path(__file__).resolve().parents[1] / "scripts/project_asset_baseline.py"
        runpy.run_path(str(script), init_globals={"Import": lambda _: None, "env": Build()})
        return (self.root / "build/generated/project_assets.h").read_text()

    def test_only_committed_project_bytes_establish_ownership(self):
        self.git("init")
        image = self.root / "data/clockface/stock/face.png"
        image.parent.mkdir(parents=True)
        image.write_bytes(b"packaged\n\x00stock")
        manifest = self.root / "data/loading/stock/loading.json"
        manifest.parent.mkdir(parents=True)
        manifest.write_bytes(b"packaged manifest")
        (self.root / "data/other.png").write_bytes(b"shared image")
        excluded = ["vMac.ROM", "disk9.dsk", "screensaver/photo.jpg",
                    "downloaded/my.mp3", ".maclock-stock-v1"]
        for name in excluded:
            path = self.root / "data" / name
            path.parent.mkdir(exist_ok=True)
            path.write_bytes(b"synthetic private data")
        self.git("add", "data")
        self.git("commit", "-m", "Synthetic stock files")
        stock = self.generate()
        self.assertIn(hashlib.sha256(image.read_bytes()).hexdigest(), stock)
        self.assertIn(hashlib.sha256(manifest.read_bytes()).hexdigest(), stock)
        self.assertIn("/other.png", stock)
        for name in excluded:
            self.assertNotIn(name, stock)
        self.assertNotIn(hashlib.sha256(b"synthetic private data").hexdigest(), stock)

        image.write_bytes(b"staged local artwork")
        image.with_name("personal.png").write_bytes(b"new local file")
        self.git("add", "data/clockface")
        manifest.write_bytes(b"unstaged local layout")
        self.assertEqual(self.generate(), stock)

    def test_no_history_claims_no_ownership(self):
        self.git("init")
        image = self.root / "data/clockface/mine/photo.png"
        image.parent.mkdir(parents=True)
        image.write_bytes(b"personal")
        self.git("add", "data")
        self.assertNotIn("/clockface/", self.generate())
