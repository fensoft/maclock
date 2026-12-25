"""Embed only tracked project fingerprints, never local user media."""
Import("env")

import hashlib
import json
from pathlib import Path
import subprocess


root = Path(env.subst("$PROJECT_DIR"))
target = Path(env.subst("$BUILD_DIR")) / "generated" / "project_assets.h"
try:
    tracked = subprocess.check_output(
        ["git", "ls-files", "-z", "--", "data/clockface", "data/loading"],
        cwd=root,
    ).decode("utf-8").split("\0")
except (OSError, subprocess.CalledProcessError):
    # Source archives may lack Git metadata. Preserve all existing projects.
    tracked = []
    print("No Git asset inventory: OTA will preserve existing project files")

lines = ["static constexpr ProjectAsset kBundledProjects[] = {", "    {nullptr, nullptr},"]
for name in sorted(filter(None, tracked)):
    path = root / name
    if not path.is_file() or path.is_symlink():
        continue
    device_path = "/" + path.relative_to(root / "data").as_posix()
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    lines.append(f'    {{{json.dumps(device_path)}, "{digest}"}},')
lines.append("};\n")
content = "\n".join(lines)
target.parent.mkdir(parents=True, exist_ok=True)
if not target.exists() or target.read_text() != content:
    target.write_text(content)
