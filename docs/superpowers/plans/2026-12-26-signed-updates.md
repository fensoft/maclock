# Signed updates implementation plan

**Goal:** Authenticate official updates without locking direct flashing.
**Architecture:** Verify firmware-only UF2 on upload, and the complete release
manifest before OTA or asset refresh. Keep the existing inactive slot and journal.
**Tech stack:** Python cryptography, libsodium Ed25519, Arduino Update, GitHub Actions.
**Spec:** [Signed update formats and operations](../../SIGNED-UPDATES.md)

## Global constraints
No eFuses, bootloader changes, private keys in the checkout, or BIN fallback after a failed UF2 verification.

## Tasks
- [x] Exercise packaging with ephemeral keys, a wrong key and corrupt artifacts.
- [x] Add tag-only signing and publish UF2 alongside the existing BIN and ZIP.
- [x] Reject malformed, truncated, reordered and unsigned UF2 uploads before activation.
- [x] Publish BIN for legacy devices; require signed UF2 starting with 2.0.0.
- [x] Match the ESP image descriptor and release version, including tagged builds.
- [x] Verify signed manifest bytes before parsing on both download paths.
- [x] Update the five panel languages and run host, web and firmware checks.
- [x] Provision the repository secret and compare its derived public key in CI.

## Review focus
Check abort/retry, exact slot limits, key mismatch, tampered asset metadata and
legacy direct flashing. No USB disk is required for multipart web uploads.
