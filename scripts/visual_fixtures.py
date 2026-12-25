"""Render isolated documentation and regression fixtures without real emulator media."""
import os
from pathlib import Path
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]


LANGUAGES = {"en": 0, "fr": 1, "es": 2, "de": 3, "it": 4}
# BootOptionsPage order. Display and Face Details no longer have standalone pages.
PAGES = {name: index for index, name in enumerate((
    "configuration-hub", "language", "regional", "date-time", "clock-face",
    "face-style", "screensaver", "night-schedule", "night-behavior", "chime-mode",
    "chime-sound", "chime-volume", "quiet-hours", "start-mode", "preferences",
    "wifi", "tools", "software-update-page", "about",
))}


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
