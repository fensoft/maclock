import hashlib
import json
from pathlib import Path
import struct
import subprocess
import shutil
import sys
import tempfile
import unittest

try:
    from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey
except ImportError:
    Ed25519PrivateKey = None


@unittest.skipUnless(Ed25519PrivateKey, "release signing requires cryptography")
class SignedReleaseTests(unittest.TestCase):
    def test_signed_release(self):
        from scripts import sign_release as signer
        from scripts import package_release as package

        key = Ed25519PrivateKey.generate()
        public = key.public_key().public_bytes_raw()
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            firmware = bytes(range(256)) * 3 + b"end"
            manifest = {}
            for field, name, data in (("firmware", package.FIRMWARE_NAME, firmware),
                                      ("assets", package.ASSETS_NAME, b"zip")):
                (root / name).write_bytes(data)
                manifest[field] = dict(name=name, size=len(data), sha256=hashlib.sha256(data).hexdigest())
            payload = json.dumps(manifest).encode()
            path = root / package.MANIFEST_NAME
            path.write_bytes(payload)
            with self.assertRaises(ValueError):
                signer.sign(root, Ed25519PrivateKey.generate(), public)
            (root / package.ASSETS_NAME).write_bytes(b"bad")
            with self.assertRaises(ValueError):
                signer.sign(root, key, public)
            (root / package.ASSETS_NAME).write_bytes(b"zip")
            signer.sign(root, key, public)
            self.assertEqual((root / package.FIRMWARE_NAME).read_bytes(), firmware)
            self.assertEqual((root / package.ASSETS_NAME).read_bytes(), b"zip")
            signed = json.loads(path.read_bytes())
            key.public_key().verify(bytes.fromhex(signed.pop("signature")),
                                    b"Maclock-manifest-v1:" + hashlib.sha256(payload).digest())
            self.assertEqual(signed, manifest)
            uf2 = (root / signer.UF2_NAME).read_bytes()
            self.assertEqual(len(uf2), 5 * 512)
            image = bytearray()
            for n in range(5):
                block = uf2[n*512:(n+1)*512]
                _, _, flags, address, size, number, count, family = struct.unpack_from("<8I", block)
                self.assertEqual((number, count, family), (n, 5, 0xc47e5767))
                if n == 4:
                    self.assertEqual((flags, size), (0x2001, 64))
                    key.public_key().verify(block[32:96], b"Maclock-uf2-v1:" + hashlib.sha256(image).digest())
                else:
                    self.assertEqual((flags, address), (0x2000, len(image)))
                    image.extend(block[32:32+size])
            self.assertEqual(image, firmware)
            for line in (root / package.CHECKSUMS_NAME).read_text().splitlines():
                digest, name = line.split()
                self.assertEqual(digest, package.sha256_file(root / name))

            if sys.platform.startswith("linux") or Path("/opt/homebrew/opt/libsodium").exists():
                # Build against the ephemeral trust anchor, never the release seed.
                repo = Path(__file__).resolve().parents[1]
                for header in ("signed_uf2.h", "update_signature.h"):
                    shutil.copy(repo / "include" / header, root)
                (root / "update_public_key.h").write_text(
                    f'inline constexpr char kUpdatePublicKey[] = "{public.hex()}";\n')
                flags = (["-I/opt/homebrew/opt/libsodium/include", "-L/opt/homebrew/opt/libsodium/lib"]
                         if sys.platform == "darwin" else [])
                probe = root / "probe"
                subprocess.run(["c++", "-std=c++17", "-I", root, *flags,
                                repo / "tests/signed_update_probe.cpp", "-lsodium", "-o", probe],
                               check=True)
                subprocess.run([probe, path, root / signer.UF2_NAME,
                                root / package.FIRMWARE_NAME], check=True)
