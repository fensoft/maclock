Import("env")

import hashlib
import os
import re
import shutil
import subprocess
import unicodedata
from pathlib import Path


project_dir = Path(env.subst("$PROJECT_DIR"))
web_dir = project_dir / "web" / "control-panel"
header_path = Path(env.subst("$BUILD_DIR")) / "generated" / "control_panel_page.h"
fingerprint_pattern = re.compile(
    r"Web source SHA-256: ([0-9a-f]{64})"
)


def source_files():
    # Match html-to-header.mjs byte-for-byte, independent of host locale.
    files = []
    for directory, dirs, names in os.walk(web_dir):
        dirs[:] = [name for name in dirs if name not in ("node_modules", "dist")]
        for name in names:
            if name in (".DS_Store", "Thumbs.db") or name.startswith("._"):
                continue
            path = Path(directory) / name
            relative = unicodedata.normalize("NFC", path.relative_to(web_dir).as_posix())
            files.append((relative.encode("utf-8"), path))
    return sorted(files, key=lambda entry: entry[0])


def source_fingerprint():
    digest = hashlib.sha256()
    for name, path in source_files():
        digest.update(name)
        digest.update(b"\0")
        digest.update(path.read_bytes())
        digest.update(b"\0")
    return digest.hexdigest()


def generated_fingerprint():
    if not header_path.exists():
        return None
    match = fingerprint_pattern.search(
        header_path.read_text(errors="replace")
    )
    return match.group(1) if match else None


fingerprint = source_fingerprint()
if generated_fingerprint() != fingerprint:
    npm = shutil.which("npm")
    if not npm:
        raise RuntimeError(
            "npm is required to rebuild the Maclock control panel"
        )

    vite = web_dir / "node_modules" / ".bin" / "vite"
    installed_lock = web_dir / "node_modules" / ".package-lock.json"
    package_lock = web_dir / "package-lock.json"
    stamp = installed_lock.parent / ".maclock-lock-digest"
    lock_digest = hashlib.sha256(package_lock.read_bytes()).hexdigest()
    dependencies_stale = (
        not vite.exists()
        or not installed_lock.exists()
        or not stamp.exists()
        or stamp.read_text() != lock_digest
    )
    if dependencies_stale:
        subprocess.run(
            [npm, "ci", "--no-audit", "--no-fund"],
            cwd=web_dir,
            check=True,
        )

    subprocess.run(
        [npm, "run", "build"],
        cwd=web_dir,
        env={
            **os.environ,
            "CONTROL_PANEL_HEADER_PATH": str(header_path),
        },
        check=True,
    )

    if dependencies_stale:
        stamp.write_text(lock_digest)

    if generated_fingerprint() != fingerprint:
        raise RuntimeError(
            "control-panel header fingerprint does not match its sources"
        )

env.Depends(
    env.subst("$BUILD_DIR/${PROGNAME}.elf"),
    str(header_path),
)
env.Append(CPPPATH=[str(header_path.parent)])
