"""Embed project fingerprints from the committed tree, never the index or worktree."""
Import("env")

import hashlib
import io
import json
from pathlib import Path
import subprocess


def committed_projects(root):
    # Read HEAD once and address the resulting blobs by ID, even if the
    # working files are modified, missing or staged for a later commit.
    tree = subprocess.check_output(
        ["git", "ls-tree", "-rz", "HEAD", "--", "data/clockface", "data/loading"],
        cwd=root, stderr=subprocess.PIPE,
    )
    files = []
    for record in tree.split(b"\0"):
        if not record:
            continue
        metadata, name = record.split(b"\t", 1)
        mode, kind, oid = metadata.split()
        if kind == b"blob" and mode in (b"100644", b"100755"):
            files.append((name.decode("utf-8")[len("data"):], oid))
    data = io.BytesIO(subprocess.check_output(
        ["git", "cat-file", "--batch"], cwd=root,
        input=b"".join(oid + b"\n" for _, oid in files),
    ))
    for path, oid in files:
        actual, kind, size = data.readline().split()
        content = data.read(int(size))
        if actual != oid or kind != b"blob" or len(content) != int(size) or data.read(1) != b"\n":
            raise ValueError("Incomplete stock project inventory")
        yield path, hashlib.sha256(content).hexdigest()


root = Path(env.subst("$PROJECT_DIR"))
target = Path(env.subst("$BUILD_DIR")) / "generated" / "project_assets.h"
try:
    tracked = sorted(committed_projects(root))
except (OSError, ValueError, subprocess.CalledProcessError):
    # Source archives may lack Git metadata. Preserve all existing projects.
    tracked = []
    print("No Git asset inventory: OTA will preserve existing project files")

lines = ["static constexpr ProjectAsset kBundledProjects[] = {", "    {nullptr, nullptr},"]
for device_path, digest in tracked:
    lines.append(f'    {{{json.dumps(device_path)}, "{digest}"}},')
lines.append("};\n")
content = "\n".join(lines)
target.parent.mkdir(parents=True, exist_ok=True)
if not target.exists() or target.read_text() != content:
    target.write_text(content)
