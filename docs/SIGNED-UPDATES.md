# Signed updates

For a manual update, download **maclock-lolin-s3-firmware.uf2** from a
published release. Use Software Update in the web panel, approve maintenance
on the clock and restart after validation. This changes only the application.
For firmware and built-in assets together use the GitHub update action.
Asset refresh also requires a signed release. A rejected upload leaves the
current application selected; retry with a complete official file.

An older installation does not yet authenticate its first upgrade. Bootstrap
from a trusted BIN via direct flashing or the old panel, following the
[bridge procedure](OTA-BRIDGE.md).

## Transition at 2.0.0

Every release publishes both the original `maclock-lolin-s3-firmware.bin` and
the signed UF2. The schema-1 manifest still describes the raw BIN and ZIP;
older clients can ignore its additional signature field.

* Devices running **1.x** can install the 2.0.0 BIN using their existing updater.
* **From 2.0.0 inclusive**, both the panel and GitHub OTA require signed UF2.
  If UF2 is missing or invalid, the update fails without retrying the BIN.
  The installed version sets this rule, not the version being downloaded.
* GitHub OTA and asset refresh require a signed manifest. The decoded
  firmware must match the BIN size and hash.

This does not add a USB mass-storage device, set eFuses, enable Secure Boot, encrypt firmware or prevent replay of
an older signed UF2. Direct USB flashing with PlatformIO or esptool is unchanged.

## Release operations

Local builds default to the version in [maclock_version.h](../include/maclock_version.h).
A release tag overrides it via `MACLOCK_BUILD_VERSION`. Packaging checks the
application descriptor against the requested release version before signing.

The validation job builds an unsigned staging package. Only the publish job
on a version tag signs it. Use the published release, not the validation
artifact. The Actions secret `MACLOCK_ED25519_PRIVATE_KEY` is the standard
base64 encoding of a raw 32-byte Ed25519 seed, without a newline. Store it
as an Actions secret, not a variable. Never commit it, put it on the command
line, or include it in a build artifact. Keep an independent secure backup.
Restrict who may edit workflows and create release tags: they control what
is signed. A missing key or mismatch with [the pinned public key](../include/update_public_key.h)
blocks publication. For rotation distribute a firmware trusting the successor
with the old signer first, or reflash directly; simply replacing the secret
would strand installed devices.

Run signing tests from the repository root with Python cryptography >= 41,
a C++17 compiler and libsodium development headers installed:

```sh
python -m unittest discover -s tests -p test_signed_release.py
```

Tests use ephemeral keys. Never sign test builds with the release seed.

## Wire format v1

* Web and GitHub UF2: ordered 512-byte [UF2 blocks](https://github.com/microsoft/uf2)
  with [ESP32-S3 family](https://github.com/microsoft/uf2/blob/master/utils/uf2families.json)
  0xc47e5767, flags 0x2000, contiguous offsets from zero, 256 bytes of
  firmware per block except the last data block (1–256). Remaining padding
  is zero. One final block (flags 0x2001, address zero, included in the count)
  carries a 64-byte Ed25519 signature over ASCII `Maclock-uf2-v1:` followed
  by the raw SHA-256 digest of the reconstructed firmware. Offsets never
  select a physical destination. The updater selects the inactive OTA slot.
* GitHub: sign ASCII `Maclock-manifest-v1:` followed by the raw SHA-256 digest
  of the original UTF-8 manifest including its final newline. Insert
  `"signature":"<128 lowercase hex digits>",` immediately after the opening
  brace. No other bytes may change. The firmware verifies before parsing,
  then checks the signed sizes and hashes of the BIN, ZIP and individual
  assets through the existing OTA pipeline. SHA256SUMS is informational.
