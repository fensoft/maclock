import hashlib
import os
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

    def prepare(self, **environment):
        return subprocess.run(["bash", self.script], cwd=self.root / "patches",
                              env={**os.environ, **environment}, capture_output=True, text=True)

    def test_missing_archive_retries_without_publishing_a_partial_download(self):
        source = self.archive.rename(self.root / "fixture.tgz")
        # A controlled local curl replacement records every requested URL.
        curl = self.root / "curl"
        curl.write_text("""#!/bin/sh
set -eu
while [ "$#" -gt 0 ]; do
    case "$1" in
        https://*) echo "$1" >> "$FIXTURES/requests" ;;
        -o) shift; output=$1 ;;
    esac
    shift
done
if [ "$MODE" = valid ]; then
    cp "$FIXTURES/fixture.tgz" "$output"
else
    echo incomplete > "$output"
    if [ "$MODE" = interrupted ]; then exit 18; fi
fi
""")
        curl.chmod(0o755)
        env = dict(PATH=str(self.root) + os.pathsep + os.environ["PATH"],
                   FIXTURES=str(self.root))
        for mode in ("interrupted", "corrupt"):
            with self.subTest(mode=mode):
                run = self.prepare(MODE=mode, **env)
                self.assertNotEqual(run.returncode, 0)
                self.assertFalse(self.archive.exists())
                self.assertFalse(self.output.exists())
                self.assertFalse(list(self.root.glob(".prepare.*")))
        run = self.prepare(MODE="valid", **env)
        self.assertEqual(run.returncode, 0, run.stderr)
        self.assertEqual(self.archive.read_bytes(), source.read_bytes())
        self.assertEqual((self.output / "src/MINEM68K.c").read_text(), "after\n")
        self.assertEqual(self.prepare(MODE="interrupted", **env).returncode, 0)
        self.assertEqual((self.root / "requests").read_text().splitlines(),
                         ["https://www.gryphel.com/d/minivmac/minivmac-36.04/" + NAME] * 3)
        self.assertFalse((self.root / "data").exists())

    def test_extraction_failure_after_checksum_does_not_publish_tree(self):
        # Pin the fixture digest to the damaged bytes to reach the tar step.
        valid = self.archive.read_bytes()
        damaged = valid[:16]
        self.archive.write_bytes(damaged)
        self.script.write_text(self.script.read_text().replace(
            hashlib.sha256(valid).hexdigest(), hashlib.sha256(damaged).hexdigest()))
        run = self.prepare()
        self.assertNotEqual(run.returncode, 0)
        self.assertNotIn("checksum", run.stderr)
        self.assertFalse(self.output.exists())
        self.assertFalse(list(self.root.glob(".prepare.*")))
        self.assertEqual(self.archive.read_bytes(), damaged)

    def test_asc_patch_applies_inside_a_file_without_fuzz(self):
        # GNU patch treats unequal leading/trailing context as a file
        # boundary at fuzz 0. Keep code on both sides of the actual hunk.
        patch = ROOT / "patches/asc_interrupt_pulsenotify.patch"
        source = self.root / "src/minivmac/src/ASCEMDEV.c"
        source.parent.mkdir(parents=True)
        prefix = ("// preceding code\n" * 60 + "#ifdef ASC_interrupt_PulseNtfy\n"
                  "IMPORTPROC ASC_interrupt_PulseNtfy(void);\n")
        suffix = "#endif\nvoid next_function(void) {}\n"
        source.write_text(prefix + suffix)
        with patch.open("rb") as stream:
            result = subprocess.run(["patch", "-p0", "-f", "-F", "0"], stdin=stream,
                                    cwd=self.root, capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertEqual(source.read_text(), prefix + "#else\n"
                         "#define ASC_interrupt_PulseNtfy() do { } while (0)\n" + suffix)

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
