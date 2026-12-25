"""Embed release fingerprints from the committed tree, never the index or worktree."""
Import("env")

import hashlib
import io
import json
import runpy
from pathlib import Path
import subprocess


def committed_assets(root):
    # Use the release packager's exclusions before even requesting blob
    # bytes. ROMs, disks and personal downloads are never stock assets.
    safe_asset = runpy.run_path(str(root / "scripts/package_release.py"))["safe_asset"]
    # Read HEAD once and address the resulting blobs by ID, even if the
    # working files are modified, missing or staged for a later commit.
    tree = subprocess.check_output(
        ["git", "ls-tree", "-rz", "HEAD", "--", "data"],
        cwd=root, stderr=subprocess.PIPE,
    )
    files = []
    for record in tree.split(b"\0"):
        if not record:
            continue
        metadata, name = record.split(b"\t", 1)
        mode, kind, oid = metadata.split()
        relative = name.decode("utf-8")[len("data/"):]
        if kind == b"blob" and mode in (b"100644", b"100755") and safe_asset(relative):
            files.append(("/" + relative, oid))
    data = io.BytesIO(subprocess.check_output(
        ["git", "cat-file", "--batch"], cwd=root,
        input=b"".join(oid + b"\n" for _, oid in files),
    ))
    for path, oid in files:
        actual, kind, size = data.readline().split()
        content = data.read(int(size))
        if actual != oid or kind != b"blob" or len(content) != int(size) or data.read(1) != b"\n":
            raise ValueError("Incomplete stock asset inventory")
        yield path, hashlib.sha256(content).hexdigest()


root = Path(env.subst("$PROJECT_DIR"))
target = Path(env.subst("$BUILD_DIR")) / "generated" / "project_assets.h"
try:
    tracked = sorted(committed_assets(root))
except (OSError, ValueError, subprocess.CalledProcessError):
    # Source archives may lack Git metadata. Preserve all existing assets.
    tracked = []
    print("No Git asset inventory: OTA will preserve existing assets")

lines = ["static constexpr ProjectAsset kBundledAssets[] = {", "    {nullptr, nullptr},"]
for device_path, digest in tracked:
    lines.append(f'    {{{json.dumps(device_path)}, "{digest}"}},')
lines.append("};\n")
content = "\n".join(lines)
target.parent.mkdir(parents=True, exist_ok=True)
if not target.exists() or target.read_text() != content:
    target.write_text(content)
