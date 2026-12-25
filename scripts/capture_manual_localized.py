#!/usr/bin/env python3
"""Capture matching configuration screenshots in every supported language."""

from pathlib import Path
import argparse
import os
import tempfile
from visual_fixtures import capture
import json
import subprocess
import time
from urllib.parse import urlencode
from urllib.request import Request, urlopen

from PIL import Image, ImageChops, ImageStat


ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "img" / "manual"
PORT = 18112
LANGUAGES = {"en": 0, "fr": 1, "es": 2, "de": 3, "it": 4}
# BootOptionsPage order. Display and Face Details no longer have standalone pages.
PAGES = {name: index for index, name in enumerate((
    "configuration-hub", "language", "regional", "date-time", "clock-face",
    "face-style", "screensaver", "night-schedule", "night-behavior", "chime-mode",
    "chime-sound", "chime-volume", "quiet-hours", "start-mode", "preferences",
    "wifi", "tools", "software-update-page", "about",
))}


def api(path: str, values: dict | None = None) -> dict:
    request = Request(
        f"http://127.0.0.1:{PORT}{path}",
        data=urlencode(values).encode() if values is not None else None,
        method="POST" if values is not None else "GET")
    with urlopen(request) as response:
        return json.load(response)


def set_language(language: int) -> None:
    appearance = api("/api/state")["appearance"]
    values = {
        "language": language, "face": appearance["face"],
        "theme": appearance["theme"], "brightness": 12,
        "hourFormat": appearance["hourFormat"],
        "leadingZero": int(appearance["leadingZero"]),
        "seconds": int(appearance["seconds"]),
        "weekday": int(appearance["weekday"]),
        "accent": appearance["accent"], "fontSize": appearance["fontSize"],
        "weather": int(appearance["weather"]),
        "flipSpeed": appearance["flipSpeed"],
    }
    if not api("/api/appearance", values).get("ok"):
        raise RuntimeError("Could not select language")


def geometry() -> tuple[int, int]:
    for attempt in range(20):
        try:
            output = subprocess.check_output((
                "osascript", "-e",
                'tell application "Maclock Simulator" to activate',
                "-e", "delay 0.2", "-e",
                'tell application "System Events" to tell process '
                '"Maclock Simulator" to get position of window 1'), text=True)
            x, y = (int(value.strip()) for value in output.split(","))
            return x + 9, y + 66
        except subprocess.CalledProcessError:
            if attempt == 19:
                raise
            time.sleep(0.5)
    raise RuntimeError("Maclock Simulator window is unavailable")


def screenshot(destination: Path) -> None:
    desktop_path = Path("/private/tmp/maclock-localized-manual.png")
    left, top = geometry()
    subprocess.check_call(("screencapture", "-x", str(desktop_path)))
    with Image.open(desktop_path) as desktop:
        image = desktop.crop((left, top, left + 608, top + 448))
        image = image.resize((304, 224), Image.Resampling.NEAREST)
        destination.parent.mkdir(parents=True, exist_ok=True)
        image.save(destination, optimize=True)


def similarity(reference: Path, localized: Path) -> float:
    with Image.open(reference) as left, Image.open(localized) as right:
        left = left.convert("L").resize((76, 56), Image.Resampling.BOX)
        right = right.convert("L").resize((76, 56), Image.Resampling.BOX)
        difference = ImageChops.difference(left, right)
        mean = ImageStat.Stat(difference).mean[0]
        return max(0.0, 100.0 * (1.0 - mean / 255.0))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--simulator", default=os.environ.get("MACLOCK_SIMULATOR"),
                        help="Use deterministic headless fixtures instead of the active window")
    parser.add_argument("--output", type=Path, default=OUT)
    args = parser.parse_args()
    if args.simulator:
        with tempfile.TemporaryDirectory() as tmp:
            directory = Path(tmp)
            capture(args.simulator, directory, "manual")
            for code, language in LANGUAGES.items():
                target = args.output if code == "en" else args.output / code
                target.mkdir(parents=True, exist_ok=True)
                for name, page in PAGES.items():
                    with Image.open(directory / f"{language}-{page}.ppm") as panel:
                        if panel.size != (320, 240):
                            raise RuntimeError(f"Unexpected panel size: {panel.size}")
                        panel.crop((0, 16, 304, 240)).save(target / f"{name}.png", optimize=True)
        return
    for name, page in PAGES.items():
        result = api("/api/manual/page", {"page": page})
        if not result.get("ok"):
            raise RuntimeError(result)
        time.sleep(0.15)
        reference = args.output / f"{name}.png"
        for code, language in LANGUAGES.items():
            set_language(language)
            time.sleep(0.12)
            destination = (
                reference if code == "en" else args.output / code / f"{name}.png")
            screenshot(destination)
            if code != "en":
                score = similarity(reference, destination)
                minimum_score = 65.0 if name == "language" else 72.0
                if score < minimum_score:
                    raise RuntimeError(
                        f"{code}/{name} differs from English layout: {score:.1f}%")
                print(f"{code}/{name}: {score:.1f}%")
        set_language(0)


if __name__ == "__main__":
    main()
