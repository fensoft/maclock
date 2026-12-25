"""Record resolved build inputs without collecting credentials or local paths."""
import argparse
import gzip
import hashlib
import json
from pathlib import Path
import platform
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
PANEL = ROOT / "web/control-panel"


def digest(data):
    return hashlib.sha256(data).hexdigest()


def compare_headers(clean, actual):
    raw = actual.read_bytes()
    if clean.read_bytes() != raw:
        raise ValueError("The clean and target control-panel headers differ")
    text = raw.decode("utf-8")
    source = re.search(r"Web source SHA-256: ([0-9a-f]{64})", text)
    data = re.search(r"kControlPanelPageGzip\[\] PROGMEM = \{([^}]*)\}", text)
    if not source or not data:
        raise ValueError("Missing embedded panel or source fingerprint")
    compressed = bytes(int(byte, 16) for byte in re.findall("0x([0-9a-fA-F]{2})", data[1]))
    checksum = digest(compressed)
    if f'W/"{checksum}"' not in text:
        raise ValueError("Embedded panel does not match its ETag")
    html = gzip.decompress(compressed)
    return dict(sourceSha256=source[1], gzipBytes=len(compressed), gzipSha256=checksum,
                htmlBytes=len(html), htmlSha256=digest(html))


def platform_packages(text):
    result = {}
    for line in text.splitlines():
        # Exclude "(required: ...)" fields, which can contain machine paths.
        line = line.lstrip("│├─└ |+-\u0060").removeprefix("Platform ")
        match = re.match(r"^([\w .+-]+) @ ([\w.+-]+)(?: |$)", line)
        if match:
            result[match[1]] = match[2]
    if "espressif32" not in result or "framework-arduinoespressif32" not in result:
        raise ValueError("Missing PlatformIO board or framework version")
    return result


def git_revision(directory):
    if not (directory / ".git").exists():
        raise ValueError(f"No Git checkout for {directory.name}")
    return subprocess.check_output(["git", "rev-parse", "--verify", "HEAD"],
                                   cwd=directory, text=True).strip()


def desktop_packages(build):
    cache = (build / "CMakeCache.txt").read_text(encoding="utf-8")
    overrides = dict(re.findall(r"^FETCHCONTENT_SOURCE_DIR_(\w+):PATH=(.*)$", cache, re.M))
    declarations = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    inputs = re.findall(r"FetchContent_Declare\(\s*(\w+)[^)]*?GIT_TAG\s+([^\s)]+)", declarations)
    if not inputs:
        raise ValueError("No desktop FetchContent inputs found")
    result = {}
    for name, tag in inputs:
        source = Path(overrides.get(name.upper()) or build / "_deps" / (name.lower() + "-src"))
        result[name] = dict(tag=tag, revision=git_revision(source))
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--pio-list", type=Path, help="Output of pio pkg list -e lolin_s3")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    lock = (PANEL / "package-lock.json").read_bytes()
    packages = json.loads(lock)["packages"]
    dependencies = packages[""]["devDependencies"]
    installed = {}
    for name in dependencies:
        info = PANEL / "node_modules" / name / "package.json"
        installed[name] = json.loads(info.read_text(encoding="utf-8"))["version"]
        if installed[name] != packages["node_modules/" + name]["version"]:
            raise ValueError(f"Installed {name} differs from the lock file")
    report = {
        "revision": git_revision(ROOT),
        "system": platform.system(),
        "node": subprocess.check_output(["node", "--version"], text=True).strip(),
        "packageLockSha256": digest(lock),
        "web": installed,
        "panel": compare_headers(ROOT / ".pio/generated/control_panel_page.h",
                                 args.build / "generated/control_panel_page.h"),
    }
    if args.pio_list:
        report["platformio"] = platform_packages(args.pio_list.read_text(encoding="utf-8"))
    else:
        report["desktop"] = desktop_packages(args.build)
    args.output.parent.mkdir(exist_ok=True, parents=True)
    args.output.write_text(json.dumps(report, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print(f"Verified embedded panel: {report['panel']['gzipBytes']} bytes; wrote {args.output.name}")


if __name__ == "__main__":
    main()
