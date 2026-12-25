"""Inspect linked ESP32-S3 sections; this is not a runtime heap measurement."""
import argparse
from pathlib import Path
import re
import shutil
import subprocess

SECTIONS = (".dram0.data", ".dram0.bss", ".iram0.vectors", ".iram0.text",
            ".flash.appdesc", ".flash.text", ".flash.rodata")


def report(sizes, link_map, symbols, top=8):
    # Output sections begin in column zero. Input subsections, symbols,
    # debug information, NOLOAD padding and alias windows are not payload.
    mapped = {name: (int(start, 16), int(size, 16))
              for name, start, size in re.findall(
                  r"^(\.\S+)\s+(0x[\da-fA-F]+)\s+(0x[\da-fA-F]+)\b", link_map, re.M)}
    sections = {name: (int(start), int(size))
                for name, size, start in re.findall(
                    r"^(\.\S+)[ \t]+(\d+)[ \t]+(\d+)\b", sizes, re.M) if name in SECTIONS}
    if not {".dram0.bss", ".dram0.data"} <= sections.keys() or any(
            mapped.get(name) != bounds for name, bounds in sections.items()):
        raise ValueError("Missing or mismatched ELF and MAP sections")
    ranking = {name: {} for name in sections}
    for line in symbols.splitlines():
        fields = line.split(maxsplit=3)
        if len(fields) != 4 or not all(n.isdecimal() for n in fields[:2]):
            continue
        address, size = map(int, fields[:2])
        for name, (start, length) in sections.items():
            if size and start <= address and address + size <= start + length:
                ranking[name].setdefault((address, size), fields[3])
                break
    if not any(ranking.values()):
        raise ValueError("No sized symbols found in selected sections")
    ram = sum(size for name, (_, size) in sections.items() if name.startswith(".dram0."))
    rows = ["# ESP32-S3 · linked memory", "", f"Static DRAM (data + BSS): **{ram:,} bytes**.",
            "", "Selected output sections only. Symbol sizes may overlap; do not sum them.",
            "Heap, task stacks allocated at runtime and PSRAM usage require hardware measurements."]
    for name in SECTIONS:
        if name not in sections:
            continue
        rows.extend(["", f"## {name} · {sections[name][1]:,} bytes", "",
                     "| Bytes | Symbol |", "| ---: | --- |"])
        for (_, size), symbol in sorted(ranking[name].items(), key=lambda item: -item[0][1])[:top]:
            label = symbol.replace("|", r"\|").replace("`", "'")
            rows.append(f"| {size:,} | `{label}` |")
    return "\n".join(rows) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path, nargs="?", default=Path(".pio/build/lolin_s3"))
    parser.add_argument("--prefix", help="Toolchain prefix, including the final hyphen")
    args = parser.parse_args()
    prefix = args.prefix or "xtensa-esp-elf-"
    if not args.prefix and not shutil.which(prefix + "size"):
        prefix = str(Path.home() / ".platformio/packages/toolchain-xtensa-esp-elf/bin" / prefix)

    def read(tool, *options):
        return subprocess.check_output([prefix + tool, *options, args.build / "firmware.elf"],
                                       text=True, encoding="utf-8", errors="replace")

    print(report(read("size", "-A"), (args.build / "firmware.map").read_text(
        encoding="utf-8", errors="replace"), read("nm", "-SC", "--defined-only", "-t", "d")), end="")


if __name__ == "__main__":
    main()
