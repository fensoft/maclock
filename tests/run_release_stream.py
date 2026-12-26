"""Produce a genuine release with inert inputs, then run the device parser."""
from pathlib import Path
import subprocess
import sys
import tempfile
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import package_release as package

with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    firmware = root / "firmware.bin"
    image = bytearray(288)
    image[32:36] = bytes.fromhex("3254cdab")
    image[48:53] = b"1.2.3"
    image[80:87] = b"maclock"
    firmware.write_bytes(image)
    files = [(root / name, name) for name in ("a.txt", "b.txt")]
    for path, name in files:
        path.write_bytes(name.encode() * 200)
    args = ["fixture", "--version", "1.2.3", "--firmware", str(firmware),
            "--output", str(root)]
    with patch.object(package, "tracked_data_files", return_value=files), patch.object(sys, "argv", args):
        package.main()
    subprocess.run([sys.argv[1], root / package.MANIFEST_NAME, root / package.ASSETS_NAME], check=True)
