"""Cross-check Node header generation against PlatformIO's incremental hook."""
import os
from pathlib import Path
import runpy
import shutil
import subprocess
import tempfile
import unittest
from unittest.mock import Mock, patch

ROOT = Path(__file__).resolve().parents[1]


class PanelBuildTests(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)
        self.web = self.root / "web/control-panel"
        for directory in ("scripts", "dist", "src"):
            (self.web / directory).mkdir(parents=True)
        self.generator = self.web / "scripts/html-to-header.mjs"
        shutil.copyfile(ROOT / "web/control-panel/scripts/html-to-header.mjs", self.generator)
        self.lock = self.web / "package-lock.json"
        self.lock.write_bytes(b'{"version":"1"}')
        (self.web / "dist/index.html").write_bytes(b"<p>fixture</p>")
        self.header = self.root / "build/generated/control_panel_page.h"
        self.calls = []

    def build(self):
        env = Mock()
        env.subst.side_effect = {"$PROJECT_DIR": str(self.root), "$BUILD_DIR": str(self.root / "build"),
                                 "$BUILD_DIR/${PROGNAME}.elf": "firmware.elf"}.__getitem__
        run = subprocess.run

        def npm(argv, **kwargs):
            self.calls.append(argv[1])
            self.assertEqual(kwargs["cwd"], self.web)
            if argv[1] == "ci":
                tools = self.web / "node_modules/.bin"
                tools.mkdir(parents=True, exist_ok=True)
                (tools / "vite").touch()
                (tools.parent / ".package-lock.json").touch()
            else:
                self.assertEqual(argv[1:], ["run", "build"])
                run(["node", self.generator], **kwargs, capture_output=True)

        with patch("shutil.which", return_value="npm"), patch("subprocess.run", side_effect=npm):
            runpy.run_path(str(ROOT / "scripts/build_control_panel.py"),
                           init_globals={"Import": lambda _: None, "env": env})
        env.Depends.assert_called_once_with("firmware.elf", str(self.header))
        return self.header.read_bytes()

    def test_node_and_python_agree_on_mixed_case_and_punctuation(self):
        for name in ("Z.vue", "a-b.js", "a_b.js", "a.B.js", "é.js"):
            (self.web / "src" / name).write_bytes(b"fixture")
        clean = self.build()
        self.assertEqual(self.build(), clean)
        self.assertEqual(self.calls, ["ci", "run"])
        for name in (".DS_Store", "._a-b.js", "Thumbs.db"):
            (self.web / "src" / name).write_bytes(b"metadata")
        self.assertEqual(self.build(), clean)
        self.assertEqual(self.calls, ["ci", "run"])

    def test_lock_content_not_timestamp_controls_install(self):
        clean = self.build()
        stamp = self.lock.stat()
        self.lock.touch()
        self.assertEqual(self.build(), clean)
        self.lock.write_bytes(b'{"version":"2"}')
        os.utime(self.lock, ns=(stamp.st_atime_ns, stamp.st_mtime_ns))
        self.assertNotEqual(self.build(), clean)
        self.assertEqual(self.calls, ["ci", "run", "ci", "run"])
        (self.web / "src/new.js").write_bytes(b"new")
        incremental = self.build()
        self.header.unlink()
        self.assertEqual(self.build(), incremental)
        self.assertEqual(self.calls[-2:], ["run", "run"])
