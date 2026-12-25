from pathlib import Path
import runpy
import tempfile
import unittest


class ImageStaging(unittest.TestCase):
    def test_metadata_filtered_without_altering_media(self):
        class Build(dict):
            def subst(self, key):
                return self[key[1:]]

            def Replace(self, **args):
                self.update(args)

        with tempfile.TemporaryDirectory() as root:
            data = Path(root)
            (data / "nested").mkdir()
            (data / "nested/Thumbs.db").write_bytes(b"cache")
            (data / "._disk1.dsk").write_bytes(b"metadata")
            (data / "disk1.dsk").write_bytes(b"synthetic disk")
            env = Build(PROJECT_DATA_DIR=root)
            runpy.run_path(str(Path(__file__).parents[1] / "scripts/stage_littlefs.py"),
                           init_globals={"env": env, "Import": lambda _: None})
            stage = Path(env["PROJECT_DATA_DIR"])
            self.assertFalse((stage / "nested/Thumbs.db").exists())
            self.assertFalse((stage / "._disk1.dsk").exists())
            self.assertEqual((stage / "disk1.dsk").read_bytes(), b"synthetic disk")
            self.assertTrue((data / "nested/Thumbs.db").exists())
            env["MACLOCK_IMAGE_STAGE"].cleanup()
