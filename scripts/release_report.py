"""Compare validated Maclock release manifests. Run from the repository root."""
import argparse
import json
from pathlib import Path
import re

from scripts.package_release import BOARD_ID, MAX_ASSET_SIZE, MAX_FIRMWARE_SIZE, safe_asset


def byte_count(value):
    if type(value) is not int or value < 0:
        raise ValueError("Invalid byte count")
    return value


def fingerprint(record):
    digest = record["sha256"]
    if not isinstance(digest, str) or not re.fullmatch(r"[a-fA-F0-9]{64}", digest):
        raise ValueError("Invalid SHA-256 digest")
    return digest.lower()


def inventory(manifest):
    if (manifest["schema"] != 1 or manifest["board"] != BOARD_ID or
            not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", manifest["version"])):
        raise ValueError("Incompatible release manifest")
    files = {}
    for item in manifest["assets"]["files"]:
        path = item["path"]
        if not path.startswith("/") or not safe_asset(path[1:]) or path in files:
            raise ValueError("Unsafe or duplicate asset path")
        files[path] = (byte_count(item["size"]), fingerprint(item))
    metrics = {
        "firmwareBytes": byte_count(manifest["firmware"]["size"]),
        "archiveBytes": byte_count(manifest["assets"]["size"]),
        "unpackedBytes": sum(size for size, _ in files.values()),
        "assetCount": len(files),
    }
    if not files or not metrics["firmwareBytes"] or not metrics["archiveBytes"]:
        raise ValueError("Empty release")
    return metrics, files, fingerprint(manifest["firmware"])


def compare(current, previous=None):
    sizes, files, digest = inventory(current)
    if sizes["firmwareBytes"] > MAX_FIRMWARE_SIZE or sizes["unpackedBytes"] > MAX_ASSET_SIZE:
        raise ValueError("Current release exceeds the partition layout")
    result = {
        "version": current["version"], "board": BOARD_ID, **sizes,
        "firmwareSha256": digest,
        "otaSlotBytes": MAX_FIRMWARE_SIZE,
        "otaFreeBytes": MAX_FIRMWARE_SIZE - sizes["firmwareBytes"],
        "previousVersion": None, "delta": None,
    }
    if previous is not None:
        old, baseline, prior_digest = inventory(previous)
        result["previousVersion"] = previous["version"]
        result["previousFirmwareSha256"] = prior_digest
        result["delta"] = {key: value - old[key] for key, value in sizes.items()}
        result["delta"]["firmwareChanged"] = digest != prior_digest
        result["added"] = sorted(files.keys() - baseline.keys())
        result["removed"] = sorted(baseline.keys() - files.keys())
        result["modified"] = sorted(path for path in files.keys() & baseline.keys()
                                    if files[path] != baseline[path])
    return result


def markdown(report):
    delta = report["delta"]
    baseline = "No baseline available." if delta is None else (
        f"Compared with v{report['previousVersion']}. Firmware binary "
        f"{'changed' if delta['firmwareChanged'] else 'unchanged'}.")
    rows = [f"### Maclock v{report['version']} · {BOARD_ID}", "", baseline, "",
            "| Measure | Current | Change |", "|---|---:|---:|"]
    for key, title in (("firmwareBytes", "Firmware bytes"), ("archiveBytes", "Asset ZIP bytes"),
                       ("unpackedBytes", "Unpacked bytes"), ("assetCount", "Tracked files")):
        change = "—" if delta is None else f"{delta[key]:+,}"
        rows.append(f"| {title} | {report[key]:,} | {change} |")
    rows.extend(["", f"OTA slot margin: {report['otaFreeBytes']:,} of {report['otaSlotBytes']:,} bytes."])
    if delta is not None:
        rows.extend(["", "Asset paths: " + ", ".join(
            f"{len(report[k])} {k}" for k in ("added", "modified", "removed")) + ".",
            "Removed means absent from this package, not deleted from the device."])
    return "\n".join(rows) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("--previous", type=Path)
    parser.add_argument("--output", type=Path, default=Path("build/release-report"))
    args = parser.parse_args()
    current = json.loads(args.manifest.read_text(encoding="utf-8"))
    previous = json.loads(args.previous.read_text(encoding="utf-8")) if args.previous else None
    report = compare(current, previous)
    args.output.mkdir(parents=True, exist_ok=True)
    (args.output / "comparison.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    (args.output / "comparison.md").write_text(markdown(report), encoding="utf-8")
    print(markdown(report), end="")


if __name__ == "__main__":
    main()
