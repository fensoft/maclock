"""Exclude OS metadata only; preserve local emulator images and media."""
Import("env")

from pathlib import Path
import shutil
import tempfile


def debris(name):
    return name in {".DS_Store", "Thumbs.db"} or name.startswith("._")


source = Path(env.subst("$PROJECT_DATA_DIR"))
if any(debris(item.name) for item in source.rglob("*")):
    # Keep a reference for the lifetime of the SCons environment. Never
    # delete anything from the source directory to prepare an image.
    stage = tempfile.TemporaryDirectory(prefix="maclock-image-")
    destination = Path(stage.name) / "data"
    shutil.copytree(source, destination,
                    ignore=lambda _, names: [name for name in names if debris(name)])
    env.Replace(PROJECT_DATA_DIR=str(destination), MACLOCK_IMAGE_STAGE=stage)
    print("LittleFS: omitted desktop metadata from temporary image inputs")
