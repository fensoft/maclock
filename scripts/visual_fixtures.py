"""Render isolated documentation and regression fixtures without real emulator media."""
import os
from pathlib import Path
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def capture(simulator, directory, mode):
    data = directory / f"{mode}-data"
    ignore = ["vMac.ROM", "disk*.dsk*", "._*", ".DS_Store"]
    if mode == "legacy":
        ignore.append("loading")
    shutil.copytree(ROOT / "data", data, ignore=shutil.ignore_patterns(*ignore))
    for name in ("vMac.ROM", "disk1.dsk"):
        (data / name).write_bytes(b"fixture")
    subprocess.run(
        [simulator, "--self-test", mode, "--data-dir", data,
         "--state-dir", directory / f"{mode}-state", "--framebuffer-out", directory],
        env=dict(os.environ, TZ="UTC", LC_ALL="C"), check=True, timeout=120,
    )
