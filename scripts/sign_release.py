"""Sign already packaged Maclock artifacts. Never pass the seed on argv."""
import base64
import hashlib
import json
import os
from pathlib import Path
import struct
import sys

from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey

from scripts import package_release as package

UF2_NAME = "maclock-lolin-s3-firmware.uf2"
PUBLIC_KEY = Path(__file__).resolve().parents[1] / "include/update_public_key.h"


def uf2_blocks(image, signature):
    count = (len(image) + 255) // 256 + 1
    for number in range(count):
        metadata = number == count - 1
        offset = 0 if metadata else number * 256
        payload = signature if metadata else image[offset:offset + 256]
        yield struct.pack("<8I476sI", 0x0A324655, 0x9E5D5157, 0x2000 | metadata,
                          offset, len(payload), number, count, 0xC47E5767,
                          payload, 0x0AB16F30)


def sign(root, key, public):
    if key.public_key().public_bytes_raw() != public:
        raise ValueError("Signing key does not match the firmware trust anchor")
    manifest = root / package.MANIFEST_NAME
    raw = manifest.read_bytes()
    doc = json.loads(raw)
    if not raw.startswith(b"{") or "signature" in doc:
        raise ValueError("Expected an unsigned release manifest")
    firmware = root / package.FIRMWARE_NAME
    assets = root / package.ASSETS_NAME
    for field, path in (("firmware", firmware), ("assets", assets)):
        entry = doc[field]
        if (entry["name"] != path.name or entry["size"] != path.stat().st_size
                or entry["sha256"] != package.sha256_file(path)):
            raise ValueError(f"{field} differs from packaged manifest")
    image = firmware.read_bytes()
    if not 0 < len(image) <= package.MAX_FIRMWARE_SIZE:
        raise ValueError("Invalid firmware size")
    signature = key.sign(b"Maclock-uf2-v1:" + hashlib.sha256(image).digest())
    uf2 = root / UF2_NAME
    with uf2.open("wb") as stream:
        stream.writelines(uf2_blocks(image, signature))
    signature = key.sign(b"Maclock-manifest-v1:" + hashlib.sha256(raw).digest())
    manifest.write_bytes(b'{"signature":"' + signature.hex().encode() + b'",' + raw[1:])
    (root / package.CHECKSUMS_NAME).write_text(
        "".join(f"{package.sha256_file(path)}  {path.name}\n"
                for path in (firmware, manifest, assets, uf2)), encoding="ascii")


if __name__ == "__main__":
    seed = base64.b64decode(os.environ["MACLOCK_ED25519_PRIVATE_KEY"], validate=True)
    public = bytes.fromhex(PUBLIC_KEY.read_text().split('"')[1])
    sign(Path(sys.argv[1]), Ed25519PrivateKey.from_private_bytes(seed), public)
