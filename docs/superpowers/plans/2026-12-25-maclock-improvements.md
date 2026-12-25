# Maclock reliability and maintainability implementation plan

**Review baseline:** 2026-12-25 · Git [`6869594`](https://github.com/fensoft/maclock/commit/6869594b5264bd9ec15529a58e81a23013c088d0) · 544 tracked files. The original findings and evidence refer to this baseline. The status below tracks subsequent changes; it is not release sign-off.

**Goal:** A user should be able to edit a face, set an alarm, update the clock, restore a backup and enter or leave Mini vMac without losing work or silently disabling a core function.

**Architecture:** Keep the existing application, HAL and single-owner Arduino loop. Put explicit commit points around storage, explicit handoffs around shared resources and independently testable decisions around alarms and updates. Extract modules only after their behavior is pinned down.

**Stack:** ESP32-S3 / Arduino / PlatformIO, FreeRTOS, LVGL 9, LittleFS and NVS; Mini vMac 36.04; CMake desktop simulator; Vue 3/Vite; Node and Python release tools.

**Reference:** [Architecture](../../ARCHITECTURE.md) · [Build guide](../../../BUILD.md) · [User manual](../../../manual.md) · [Repository instructions](../../../AGENTS.md). Where these disagree, the review reports the checked-in implementation. File links open the current checkout. Numbered references open the exact lines reviewed on GitHub, before the fixes.

## Current status

**2026-12-25 · initial validation at `353918a`, checklist updated incrementally · 70/93 criteria checked across 32 tasks.**
Each ratio in the [task index](#contents) counts complete criteria, not commits.
An open line starts with the remaining gap, followed by its original scope.
**22 board-dependent** and **1 Windows cross-check** remain.
The label identifies the next missing evidence; it does not mean the whole feature is absent.

| Priority | What is in place | What still blocks sign-off |
|---|---|---|
| [Preservation](#task-01) and [restore](#task-06) | [Seven selectable groups](../../RECOVERY.md#restore-only-what-you-need), read-only preview, capacity recheck, v2 compatibility, non-secret MQTT preferences. [Archive tests](../../../tests/test_configuration_backup.py) cover 255/256/257 entries, 64 KiB settings, 159-byte paths and one byte short. | The [restore cut matrix](../../../tests/restore_power_cuts.py) covers 66 normal and 97 rollback boundaries. Physical flash durability is unverified. |
| [OTA](#task-12) and [boot](#task-14) | [163 simulated cuts](../../../tests/ota_power_cut_test.cpp) include activation, rollback and retirement of obsolete stock PNGs. No general file sweep. | Validate the [bridge](../../OTA-BRIDGE.md), two actual app slots, power cuts and free-space reserve on a spare board. |
| [Runtime](#task-21) and [emulator](#task-19) | [Runtime profiler](../../runtime-profiling.md): isolated macOS smoke test, 11/11 snapshots over 20 s, no restart. [Mocked day](../../../tests/test_profile_runtime.py): 1,441 readings, not an endurance run. | Record 24 h on hardware, input and alarm latency, power draw, [DMA](../../DMA.md) versus synchronous display, PCM and 50 emulator cycles. |
| [LAN](#task-23) and [weather](#task-22) | Verified HTTPS for geocoding and forecast. [Individual access study](../../local-access.md#individual-access-decision) and locked-route tests. | The five-minute grant still covers the trusted LAN. No individual accounts or gateway were deployed. |
| [Structure](#task-32) and [delivery](#task-29) | [18 UI units](../../../tests/test_ui_structure.py) compile independently; [view state](../../../include/ui/view_context.h) belongs to the application. | A native Windows build/test run. |

**Local checks at `353918a`:** 26 web tests, five locales, 16 CTest cases, 37 Python cases,
17 runtime probes, asset audit, macOS simulator, standard and opt-in DMA
firmware builds, and LittleFS image build. Local package check: 83 tracked
assets, 2,612,864-byte firmware in a 3,145,728-byte slot (532,864 bytes free);
ZIP integrity and all three checksum entries passed. No device flash, tag,
publication or remote CI run is implied. See the [hardware matrix](#hardware-evidence-to-attach-to-a-release-candidate).

<a id="contents"></a>

## Contents

[Current status](#current-status) · [Original review](#decision-summary) · [Verification](#what-was-reviewed-and-verified) · [Constraints](#global-constraints) · [Review focus](#review-focus) · [Release gates](#execution-and-release-gates) · [Commands](#commands-for-future-implementation-reviews) · [Hardware checks](#hardware-evidence-to-attach-to-a-release-candidate)

| Area | Tasks |
|---|---|
| [A. Protect data and recover from interruptions](#area-a) | [01 — Make release ownership explicit](#task-01) **3/4**<br>[02 — Stop destructive image uploads](#task-02) **3/3**<br>[03 — Commit a project as a unit](#task-03) **2/3**<br>[04 — Restore audio on every archive exit](#task-04) **2/3**<br>[05 — Make short manual firmware uploads retryable](#task-05) **2/3**<br>[06 — Make restore reversible across files, NVS and EEPROM](#task-06) **3/3**<br>[07 — Make backup coverage match what users expect](#task-07) **3/3** |
| [B. Correct visible behavior](#area-b) | [08 — Fix Continuous Seconds persistence](#task-08) **1/2**<br>[09 — Repair editor duplication](#task-09) **2/2**<br>[10 — Prevent lost autosaves](#task-10) **3/3**<br>[11 — Define and enforce alarm delivery](#task-11) **0/3** |
| [C. Make updates safe to resume](#area-c) | [12 — Coordinate application and asset activation](#task-12) **1/3**<br>[13 — Preflight actual space and diagnose incomplete assets](#task-13) **1/3**<br>[14 — Validate the new boot, including direct emulator launch](#task-14) **1/2**<br>[15 — Shorten critical sections and unify update admission](#task-15) **2/2**<br>[16 — Align package production with device consumption](#task-16) **3/3** |
| [D. Preserve the clock under load](#area-d) | [17 — Give time an explicit validity state](#task-17) **3/3**<br>[18 — Replace forced suspension with acknowledged handoffs](#task-18) **2/3**<br>[19 — Handle resource exhaustion without a blank screen](#task-19) **1/3**<br>[20 — Reject incomplete touch samples and bad calibration writes](#task-20) **2/3**<br>[21 — Measure loop latency before moving work to other cores](#task-21) **1/3** |
| [E. Network and integrations](#area-e) | [22 — Separate network readiness from English status text](#task-22) **2/2**<br>[23 — Define local-control permissions and media provenance](#task-23) **2/3**<br>[24 — Make MQTT delivery semantics testable](#task-24) **3/3** |
| [F. Editing, rendering and simulator fidelity](#area-f) | [25 — Share the project contract](#task-25) **3/3**<br>[26 — Reduce web coupling without changing the Macintosh UI](#task-26) **3/3**<br>[27 — Make visual regressions visible](#task-27) **2/3**<br>[28 — Close host/device behavioral gaps](#task-28) **2/3** |
| [G. Delivery and long-term structure](#area-g) | [29 — Build a fast regression gate](#task-29) **3/3**<br>[30 — Make builds reproducible and media-safe](#task-30) **4/4**<br>[31 — Correct the operating notes](#task-31) **2/3**<br>[32 — Extract modules at tested boundaries](#task-32) **3/3** |

## Decision summary

> **Historical review at `6869594`.** The risk analysis and priorities below
> describe the original code. Broad pruning has since been removed and v3
> backups include project files. Use the [current status](#current-status)
> and [recovery matrix](../../RECOVERY.md) for operational decisions.

**First ship a preservation patch, not a rewrite.** The most serious interaction is that the updater can remove a user-created clock face and the configuration archive saves its ID but not its files. A successful backup is therefore not a sufficient mitigation. Until the patch lands, independently export custom projects with their assets and copy irreplaceable disks before a full update or restore. Do not use a filesystem upload as a repair for a live device.

| Order | Independent change | Why first | Proof needed to ship |
|---|---|---|---|
| 1 | Stop deleting unknown files; protect modified built-ins (01) | Successful OTA can remove work | Before/after inventory with identical user-file hashes |
| 2 | Stage uploads and project writes (02–03) | A cancelled replacement can destroy the last copy | Abort, invalid follow-up and full-volume tests |
| 3 | Close transfer lifecycles (04–05) | An interrupted operation can leave audio or updates unavailable | Next alarm and next upload work without reboot |
| 4 | Make restore recoverable and backups explicit (06–07) | Staging today does not make the final replacement reversible | Fault injection and fresh-device round trip |
| 5 | Fix confirmed local defects (08–11) | Small independent changes with direct user benefit | Reboot, duplicate, autosave and alarm tests |
| 6 | Coordinate firmware, assets and boot health (12–16) | Firmware rollback alone cannot restore LittleFS | Power-cut matrix on a spare board |

Run **29–31** alongside the first patch. Do not wait for a new test framework, an architectural split or a full backup redesign to stop destructive pruning. If only one change fits, disable broad pruning immediately. That trades a bounded cleanup problem for preservation of files whose ownership is unknown. It does **not** solve same-path overwrites.

### What was reviewed and verified

Repository-wide inventory plus targeted source tracing across boot, settings, input, display, time, alarms, audio, sensors, networking, MQTT, web editing, backup, updates, emulator glue, desktop compatibility, build and release. Reviewed first-party behavior rather than line-auditing generated fonts, artwork, translated screenshots, hardware PDFs, third-party libraries or the ignored upstream emulator. No ROM or disk contents examined. No hardware, upload, live restore or release operations.

| Check run | Result | What it establishes |
|---|---|---|
| Python unittest discovery under [`tests/`](../../../tests/) | 4/4 passed | Deterministic asset ZIP, downloaded-path rejection, traversal rejection and corrupt ZIP rejection in the packager, not the device installer |
| Web `npm run i18n:check` | Passed: 335 static keys, 26 source files, 5 locales | Static coverage, not rendered fit or dynamic strings |
| `node scripts/audit_littlefs_assets.mjs` | Working tree failed, exit 1: unexpected `data/clockface/windows_xp/Thumbs.db` | Ignored metadata is visible to the filesystem audit; left untouched |
| Same audit, temporary tracked inputs | Passed: 83 files, 509.9 KiB; 13 clock faces and 2 loading projects | Tracked assets are clean; local tree reported 84 files, 526.4 KiB |
| Locked Vue, Node 22, isolated offline install | Both reactive layer and project clones threw `DataCloneError` | Reproduced the exact clone operation, not a full browser interaction |
| Installed ESP32-S3 NVS header and Arduino Preferences source | 16 bytes including terminator; boolean goes through `nvs_set_u8` | The 18-byte key in task 08 cannot fit |
| `ctest --preset macos-debug -N` | Three tests discovered, not run | Startup plus persistence write/verify exist; no claim about current binary |

No firmware, LittleFS, desktop or production web build was run during the initial documentation-only review. All findings below are static code-path findings unless a reproduction is listed above. Risks that depend on timing, power loss, SDK behavior or product policy have explicit experiments. No measured latency, memory headroom or failure rate is assumed.

## Global constraints

- Preserve 304×224 logical pixels at (0,16) on the 320×240 rotation-3 TFT. Keep LVGL mutations on the loop, mutually exclusive with Mini vMac. Keep normal mapped touch separate from raw emulator deltas.
- Preserve the shared I²C wiring and 100 kHz codec setup, 44.1 kHz clock MP3 and 22,255 Hz emulator PCM handoff. Do not remove synchronization without replacing its ownership guarantee.
- Preserve the `maclock` namespace, existing valid keys, EEPROM calibration and existing media paths. No automatic format. Never test destructive recovery against personal disks, ROMs, backups or the normal simulator profile.
- Actual flash layout: two 0x300000-byte application slots and a shared 0x9F0000-byte LittleFS partition starting at 0x610000. Do not assume a second filesystem or change partition layout for this plan.
- Generated Mini vMac changes belong in [`patches/`](../../../patches/) plus reproducible preparation, not in the ignored tree. Keep release assets separate from user media. Keep all five languages and both desktop platforms.
- Each numbered item is reviewable independently unless a dependency is specified. Start with its failing fixture, implement the smallest fix, repeat the fixture and relevant gates below, then review the diff separately. Suggested new files are proposals, not existing APIs.

## Review focus

1. A custom face shares an ID with a release asset, or the device has no previous inventory: preserve edits even when ownership cannot be inferred (01, 07).
2. A transfer ends before its normal response callback: release audio, storage and busy state exactly once (02, 04, 05).
3. Power fails between media replacement and settings commit, or after assets but before firmware activation: recover offline to a coherent state (06, 12–14).
4. Multiple alarms, an invalid RTC, a time jump or a long stay in settings crosses an alarm minute: never silently consume a reminder (11, 17).
5. A simulator-only success hides a hardware constraint: enforce storage limits and separately test task handoff, real flash and codec behavior (08, 18–21, 28).

---

[↑ Contents](#contents)

<a id="area-a"></a>

## A. Protect data and recover from interruptions

<a id="task-01"></a>

### 01 · P0 — Make release ownership explicit

**Evidence:** [`src/update_ota.cpp:182`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/update_ota.cpp#L182), [`270`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/update_ota.cpp#L270) selects pruning for full OTA but not refresh. [`src/update_assets.cpp:376`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/update_assets.cpp#L376) walks from root and removes non-manifest files outside [`src/update_release_check.cpp:155`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/update_release_check.cpp#L155) exclusions. Those protect downloaded sounds, slideshow photos, ROM and lowercase disks 1–6, not custom face/loading folders. Both modes also replace same-name files whose digest differs. Archive recognition at [`src/configuration_archive_zip.cpp:114`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/configuration_archive_zip.cpp#L114) covers case-insensitive 1–9, while the emulator has six drives. Mountability is not ownership.

- [x] **Full upgrade and standalone refresh now compare the entire synthetic volume after journal replay, including edited siblings and unrelated media.** — Create synthetic old/new release inventories and a volume containing an unchanged obsolete built-in, edited built-in, custom face and loading screen, unknown root file, photos, sounds, ROM and dummy disks 1, 6, 7 and 9. Test full update and refresh separately.
- [x] **The previous inventory covers all installed release assets. Unknown and edited bytes are preserved; only proven obsolete stock PNGs are retired.** — Remove the root-wide deletion pass first. For durable cleanup, retain the previous successfully installed list of paths and digests. Plan actions as keep, install, conflict or retire. Only retire an old managed file whose current bytes still match its old digest. Never infer ownership from a directory name.
- [x] **The update panel reports preserved projects in five languages. The serial log names conflicting paths and the planner protects related files.** — For an existing conflicting file, preserve the original project and its references; report a conflict or install a separate copy. With no trustworthy previous inventory, adopt identical files, install missing ones, preserve differences. Never silently label an edited file as release-owned. Keep the inventory outside its own cleanup set.
- [ ] **Board: Retirement is limited to verified project PNGs. Check cleanup failures and retry on real flash.** — Verify unknowns and modified files survive unchanged, only the proven obsolete file is retired, retries are idempotent and cleanup failures are reported. Commit inventory only after task 12's success boundary.

<a id="task-02"></a>

### 02 · P0 — Stop destructive image uploads

**Evidence:** [`src/control_panel_clockface.cpp:395–437`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/control_panel_clockface.cpp#L395-L437), [`src/control_panel_loading.cpp:214–253`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/control_panel_loading.cpp#L214-L253), [`src/control_panel_screensaver.cpp:141–186`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/control_panel_screensaver.cpp#L141-L186) open the final path in write mode, enforce the 1 MiB cap after writing and remove that path on error. The stored path is not cleared before a rejected start. A failed subsequent request can reuse an earlier destination during cleanup.

- [x] Add a shared upload fixture: save A, reject an invalid second name, cancel replacement of A at several offsets, exceed 1 MiB by one byte and simulate a short write. Assert the original A remains identical each time.
- [x] Introduce a request-scoped staged writer with begin, append, commit and idempotent abort. Reset every field on start; reject excessive chunks before writing. Only the current temporary file may be removed on abort. Check signature, dimensions and decode budget before promotion.
- [x] Use checked replacement with a recoverable old copy where overwrite semantics differ. Compare the existing backup/rename pattern in [`src/control_panel_minivmac.cpp:215`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/control_panel_minivmac.cpp#L215). Confirm no leftover temporary files, stale success response or changed pixels after a failed upload.

<a id="task-03"></a>

### 03 · P0 — Commit a project as a unit

**Evidence:** [`src/control_panel_clockface.cpp:331`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/control_panel_clockface.cpp#L331) and [`src/control_panel_loading.cpp:194`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/control_panel_loading.cpp#L194) truncate live JSON. [`web/control-panel/src/face_editor/FaceEditor.vue:308`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/web/control-panel/src/face_editor/FaceEditor.vue#L308), [`348`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/web/control-panel/src/face_editor/FaceEditor.vue#L348) saves images and JSON separately; duplication publishes JSON before asset copying finishes. A safe individual file rename is insufficient.

- [x] **The actual editor publishes two images and JSON over loopback. Each failed write preserves the previous layout and pixels immediately and across a simulator restart for both project types.** — After 02, test failure at each image and JSON write, including a replacement with unchanged image filenames. Load the old project immediately and after restart.
- [x] Stage a project revision, validate every reference against staged plus retained files, then switch the active revision. For older clients, support single-file writes safely and use distinct asset names before changing JSON. Keep current public project paths readable.
- [ ] **Board: Check the entire selection, deletion and cache sequence on the TFT.** — Update selected project IDs on successful rename; define fallback on deletion. Invalidate the affected LVGL assets only after commit. Verify preview, save, reopen, duplicate, rename, delete and restart with the same project active.

<a id="task-04"></a>

### 04 · P0 — Restore audio on every archive exit

**Evidence:** [`src/configuration_archive_import.cpp:83–146`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/configuration_archive_import.cpp#L83-L146) acquires a network transfer at upload start. Abort clears parser state but transfer release is deferred to the final handler. [`src/ui/control_panel_bindings.cpp:516`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/ui/control_panel_bindings.cpp#L516) stops playback, suspends the decoder and stops output on hardware. If a disconnect skips the handler, audio can stay off. Desktop intentionally bypasses the suspension.

- [x] **The host fixture counts acquisitions, parser cleanup and releases across cancellation, failure, repeated START, stop and duplicate finish. Late abort is also tested over HTTP.** — Simulate START → WRITE → ABORT with no final callback, repeated START, parser failure, service stop, normal completion and a late duplicate finish. Count acquisitions and releases with a fake event sink.
- [x] Give the upload session one idempotent close operation. Use it from abort, errors, service shutdown and normal finish. Protect overlapping ownership so one transfer cannot resume another's audio. Do not rely on an HTTP response for cleanup.
- [ ] **Board: Check alarm and timer audio after a physical disconnect.** — On hardware disconnect mid-transfer, then trigger a timer and alarm. Verify audible output without reboot, one resume and no stale staging tree. Specify whether a long active transfer yields to an alarm; prefer alarm priority.

<a id="task-05"></a>

### 05 · P0 — Make short manual firmware uploads retryable

**Evidence:** [`src/update_manual_upload.cpp:55–88`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/update_manual_upload.cpp#L55-L88), [`105–123`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/update_manual_upload.cpp#L105-L123) buffers a prefix. A short nonempty file can reach finish without starting the SDK writer. The early false return leaves manual-upload state set. [`src/control_panel_update.cpp:195`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/control_panel_update.cpp#L195) records failure but does not abort on this branch. The next begin checks that state.

- [x] Test lengths 0, 1, prefix−1, prefix and fragmented valid input. After every failure assert not busy, no reboot requested and a second valid begin accepted.
- [x] Centralize terminal transitions. Abort the SDK only if begun; always reset prefix length, counters, ownership and busy flag, retaining the specific error. Reset HTTP completion flags when consumed. Preserve board, slot and image checks.
- [ ] **Board: Fake SDK retry is covered; run the invalid upload and retry on a spare board.** — Test disconnect, short write and failed finalize against a fake SDK, then perform a controlled invalid-file/retry check on a test board. Never activate invalid firmware.

<a id="task-06"></a>

### 06 · P0 — Make restore reversible across files, NVS and EEPROM

**Evidence:** [`src/configuration_archive_media.cpp:113`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/configuration_archive_media.cpp#L113) removes downloaded media and existing disks before moving staged replacements, and removes the old ROM before rename. [`src/configuration_archive_import.cpp:158–203`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/configuration_archive_import.cpp#L158-L203) changes files before applying settings. [`src/ui/control_panel_bindings.cpp:151`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/ui/control_panel_bindings.cpp#L151) applies successive services with early exits. Parser abort cleans staging, not prior live data.

- [x] **Preview now checks selected manifests, resolves retained and incoming assets, and distinguishes zero from excluded categories.** — Introduce a dry-run plan: validate archive format, all settings and project references, determine included categories, inventory replacements, check free space and show what will be removed. Distinguish an omitted group from an explicitly empty one.
- [x] Persist a small recovery record before the first live change. Retain the previous settings/calibration snapshot and move old files to recoverable names. Check every operation. Apply settings only once validation succeeds; release old copies only after a durable commit. Run recovery before startup scans or emulator launch.
- [x] **163 simulator exits exercised every storage boundary of the normal and forced-rollback fixtures, including 134 NVS and three EEPROM writes. All 326 recovery boots matched the expected export.** — Inject failure before and after each move, settings write, calibration commit and cleanup. Restart twice. A pre-commit failure must recover the old set; a committed transaction must finish cleanup without reverting. If space is insufficient, refuse before mutation. Use dummy media only.

<a id="task-07"></a>

### 07 · P1 — Make backup coverage match what users expect

**Evidence:** [`src/configuration_archive_settings.cpp:66`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/configuration_archive_settings.cpp#L66) stores the custom face ID; [`src/configuration_archive_export.cpp:75–130`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/configuration_archive_export.cpp#L75-L130) includes downloaded files, floppies, loading projects and optional ROM, but no clock-face tree or slideshow photos. [`src/ui/control_panel_bindings.cpp:117`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/ui/control_panel_bindings.cpp#L117) excludes an active countdown and does not copy MQTT settings. Current archive version is 2; entry count is capped at 256.

- [x] **The seven selection rows, effects and privacy warning are checked against all five manuals.** — Publish a coverage table in the control panel and manuals: included, excluded, sensitive, replaced on restore. Warn that archives may contain personal disks and licensed media. Keep credentials out by default.
- [x] After 06, add a versioned category inventory for custom faces, assets, photos and optional non-secret MQTT preferences. Preserve the current reader's supported historical formats. Do not erase categories absent from older archives. Offer a settings-only operation separate from media replacement.
- [x] **A second profile reproduces all exported bytes, both project selections and labeled alarms. Missing sounds report the resolved path.** — Round-trip to a blank profile with no original custom files. Compare actual file hashes, selected IDs, alarm labels and sound resolution; verify missing optional content produces warnings. Test 255/256/257 entries, low space, empty groups and an old backup. Do not silently truncate exports.

[↑ Contents](#contents)

<a id="area-b"></a>

## B. Correct visible behavior

<a id="task-08"></a>

### 08 · P1 — Fix Continuous Seconds persistence

**Evidence:** [`src/settings_store.cpp:111`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/settings_store.cpp#L111), [`209`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/settings_store.cpp#L209) reads/writes `continuous_seconds`, 18 ASCII bytes. ESP32 NVS permits 15. [`desktop/src/storage_compat.cpp:178`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/desktop/src/storage_compat.cpp#L178) stores long keys and can mask the defect. This is separate from `show_seconds`.

- [x] Add a 15/16-byte boundary test for new keys and a reboot test for both booleans independently. Use a short key such as `cont_seconds`. Preserve the public JSON name `continuousSeconds`; migrate legacy desktop values before enforcing strict host writes.
- [ ] **Board: Verify both directions between the device UI and the web panel after an ESP32 restart.** — Check the write result and report persistence failure rather than falsely acknowledging a durable save. Audit generated alarm and Wi-Fi keys too. Verify UI → reboot → web and web → reboot → UI on an ESP32-S3.

<a id="task-09"></a>

### 09 · P1 — Repair editor duplication

**Evidence:** [`web/control-panel/src/face_editor/FaceEditor.vue:43`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/web/control-panel/src/face_editor/FaceEditor.vue#L43), [`58`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/web/control-panel/src/face_editor/FaceEditor.vue#L58), [`111`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/web/control-panel/src/face_editor/FaceEditor.vue#L111), [`348`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/web/control-panel/src/face_editor/FaceEditor.vue#L348). Vue deep refs expose proxies. Both direct structured clones failed in the isolated reproduction.

- [x] Add tests for a nested translated text layer, an image with a template and an entire loading project. Clone a plain validated JSON representation of project data, not reactive objects or canvas/image handles.
- [x] Allocate a unique layer ID on every duplication, copy related image/template map entries and keep the original independent. Duplicate twice, edit the second copy, save and reload. Ensure protected originals remain protected and copies are editable. Verify failed asset copy does not publish an incomplete project (03).

<a id="task-10"></a>

### 10 · P1 — Prevent lost autosaves

**Evidence:** [`web/control-panel/src/App.vue:368`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/web/control-panel/src/App.vue#L368), [`448`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/web/control-panel/src/App.vue#L448), [`553`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/web/control-panel/src/App.vue#L553), [`751–823`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/web/control-panel/src/App.vue#L751-L823). A single 500 ms timeout is shared across apps. An edit in a second app can cancel the first pending save. Each alarm save calls a full state reload; the next save reads the newly replaced state rather than a frozen batch.

- [x] With fake timers, edit appearance, switch to night mode within 500 ms, edit again and verify both posts. Edit two alarms together; assert the second request carries its edited values even if the first response contains old data.
- [x] Capture immutable payloads per section and revision, serialize requests to the device and merge only acknowledged fields. Snapshot all changed alarms before posting and refresh once after the batch. Keep failed edits dirty with retry and an explicit unsaved indicator.
- [x] Simulate slow responses, disconnect, late status poll, close/reopen and navigation. Never overwrite newer input with stale state. Prompt before leaving with uncommitted changes rather than implying success.

<a id="task-11"></a>

### 11 · P1 — Define and enforce alarm delivery

**Evidence:** [`src/alarm_service.cpp:31–65`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/alarm_service.cpp#L31-L65) stamps every matching alarm and disables all matching one-time entries but returns only the first. [`src/ui/maclock_state_machine.cpp:258`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/ui/maclock_state_machine.cpp#L258) checks only normal, date/time, alarm-editor and timer-editor states. Remaining in Boot Options for the entire minute skips that occurrence. The intended overlap policy needs a product decision.

- [ ] **Board: Simultaneous and delayed alarms are covered; verify timer overlap, audible priority and overdue indication.** — Pin the current behavior with two simultaneous one-time alarms, repeating + snoozed, timer expiry while ringing, and a 61-second settings visit. Recommended policy: queue each due ID once in slot order, disable each one-time entry only after delivery is accepted, show overdue status rather than silently dropping.
- [ ] **Board: Current-minute polling is intentional. Check editor interruption and the pre-launch warning on the device.** — Separate occurrence detection from presentation. Evaluate while in clock mode even when a view cannot be interrupted. Preserve editor drafts; resume after dismissal. Define a finite catch-up window for clock changes, not unlimited replay. Keep the emulator exclusive and explain the alarm limitation before launch.
- [ ] **Board: Exercise fired-alarm edits, power cycles and timer/audio conflicts together.** — Test snooze/dismiss per ID, midnight, weekday wrap, editing a fired alarm, power cycling and conflicting timer/audio priorities. Product alternative: a single combined ring showing all labels, with explicit group dismissal. Do not silently pick one.

[↑ Contents](#contents)

<a id="area-c"></a>

## C. Make updates safe to resume

<a id="task-12"></a>

### 12 · P1 — Coordinate application and asset activation

**Evidence:** [`src/update_assets.cpp:300–375`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/update_assets.cpp#L300-L375) verifies individual changed entries but installs them before the complete ZIP check. [`src/update_ota.cpp:176–209`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/update_ota.cpp#L176-L209) clears `assetWork` and removes `assetTarget` before downloading firmware. A failed firmware step can leave old code with a new asset set. The bootloader only rolls back the application. [`src/update_facade.cpp:30`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/update_facade.cpp#L30) reads the work flag but does not restore the pinned target.

- [x] Extract the install decision into a host-testable module. Journal operation kind, source and target versions, manifest identity and phase: preparing → staged → pending boot → committed or rolled back. Do not fetch a different latest release simply because Wi-Fi returned later.
- [ ] **Board: The bridge path is documented, not deployed or validated across two physical firmware versions.** — Reuse 01 and 06. Keep only changed files plus their prior versions as needed; verify the complete archive before publishing. Retain the old set while the new app is pending verification. Ensure old firmware can recover after a bootloader rollback; introduce a backward-compatible bridge release before depending on new recovery code.
- [ ] **Board: 163 simulated interruptions do not validate real Wi-Fi loss, flash durability or bootloader rollback.** — Test a bad final ZIP digest, failed firmware transfer, newer release appearing during retry, loss of Wi-Fi, manual reboot and automatic rollback. Compare running version, effective asset version and selected face on every boot. No unbounded retry loop.

<a id="task-13"></a>

### 13 · P1 — Preflight actual space and diagnose incomplete assets

**Evidence:** [`src/update_assets.cpp:7–34`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/update_assets.cpp#L7-L34) compares free bytes to the largest changed file, not cumulative growth. [`src/update_release_check.cpp:58`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/update_release_check.cpp#L58) probes one Macintosh JSON. [`src/update_facade.cpp:32`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/update_facade.cpp#L32), [`226`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/update_facade.cpp#L226) schedules refresh from that probe and clears the request on worker start, not success. One intact JSON says nothing about a missing PNG.

- [ ] **Board: The cumulative budget test passes; measure the eight-block reserve on the device.** — Derive peak bytes for the selected install strategy, including staged additions, retained originals, directories, journal and measured LittleFS reserve. Test two files that each fit individually but not together. Reject before mutation with required and available bytes.
- [x] Replace the single sentinel as the only health signal with a versioned completion record and cheap startup checks for selected/required assets. Offer a deeper explicit verification pass; avoid hashing every file each boot. Repair only missing or known-managed files.
- [ ] **Board: Exercise the entire missing-asset and offline matrix on a mounted device.** — Test missing probe, missing dependent image, empty mounted volume, failed mount and offline boot. Retry transient errors with bounded backoff and manual retry. Never repeatedly overwrite intentionally edited projects.

<a id="task-14"></a>

### 14 · P1 — Validate the new boot, including direct emulator launch

**Evidence:** [`src/update_facade.cpp:49–80`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/update_facade.cpp#L49-L80) marks a pending image valid after 10 seconds in tick. [`src/ui/maclock_state_machine.cpp:26–75`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/ui/maclock_state_machine.cpp#L26-L75) ignores the mount result and can enter synchronous Mini vMac before tick runs. Time elapsed is not proof of usable storage, and a long emulator session delays validation.

- [x] Record explicit mount, critical-task and display readiness; distinguish absent optional peripherals from a failed boot. On mount failure show a minimal recovery view, skip destructive provisioning and preserve the volume. Do not require internet access to validate.
- [ ] **Board: Check direct emulator boot and automatic rollback on a spare board.** — For pending verification, run bounded common health checks before honoring saved emulator mode or route through a one-time validation view. Preserve the saved choice. Test healthy offline clock, absent touch, pending emulator boot, invalid assets, failed mount, restart before confirmation and safe exit. Confirm actual rollback on a spare device.

<a id="task-15"></a>

### 15 · P1 — Shorten critical sections and unify update admission

**Evidence:** [`src/update_worker.cpp:43–66`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/update_worker.cpp#L43-L66) creates a task inside a critical section; [`src/update_facade.cpp:90–117`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/update_facade.cpp#L90-L117), [`231–250`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/update_facade.cpp#L231-L250) reads shared fields outside the lock and performs string/NVS work inside it. [`src/update_release_check.cpp:1058`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/update_release_check.cpp#L1058) publishes dynamic strings under the same mux. These are concurrency risks, not measured stalls.

- [x] Reserve a worker generation under lock, allocate/start outside it, and publish completion with the same generation. Avoid the race where a fast worker completes before the creator publishes its handle. Keep allocation, serial output and Preferences writes outside spinlocks.
- [x] **The production scheduler runs against deferred, immediate and failed task creation. Manual and automatic admission now share recovery, verification and restart guards.** — Route automatic resume, manual firmware, refresh and check through one admission function. Publish one coherent immutable snapshot per transition. Test simultaneous requests, creation failure, immediate completion, dismissal during check, OTA pending reboot and reconnect. Exactly one writer may own an install.

<a id="task-16"></a>

### 16 · P2 — Align package production with device consumption

**Evidence:** [`scripts/package_release.py:41`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/scripts/package_release.py#L41) builds from tracked data. Device constraints live separately in [`src/update_manifest.cpp`](../../../src/update_manifest.cpp), [`src/update_release_check.cpp`](../../../src/update_release_check.cpp) and [`src/update_assets.cpp`](../../../src/update_assets.cpp). [`src/update_install.cpp`](../../../src/update_install.cpp) excludes this whole path on desktop.

- [x] Generate a small real release fixture with the Python packager. Feed it through the production manifest and streaming parser using fixture readers and a fake flash sink, not a second approximate parser. Keep physical install disabled on desktop.
- [x] Verify schema, paths, protected categories, board, version, sizes, duplicate handling, supported compression, file digests, total digest and truncated streams. Reject unsupported input before live changes. Enforce the same media exclusions in the producer even for accidentally tracked files.
- [x] Add package size checks against the actual partition table. Retain HTTPS certificate verification and hashes. If independent publisher authentication is needed, use established signed-release tooling with a staged key-rotation and recovery procedure; don't build a custom scheme.

[↑ Contents](#contents)

<a id="area-d"></a>

## D. Preserve the clock under load

<a id="task-17"></a>

### 17 · P1 — Give time an explicit validity state

- [x] Trace [`src/rtc_service.cpp:70–133`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/rtc_service.cpp#L70-L133), [`src/wifi_mode.cpp:467–515`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/wifi_mode.cpp#L467-L515) and [`src/ui/maclock_state_machine.cpp:246`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/ui/maclock_state_machine.cpp#L246). The no-RTC fallback is a fixed 2000 date; adjustment does nothing without a device. A sync log should not imply the hardware accepted a time it cannot retain.
- [x] Model source, validity and age independently of display formatting. Keep the compatibility fallback but label it unsynchronized and prevent false alarm/chime delivery. Consider a monotonic software clock after successful NTP when RTC is absent. Use monotonic time for durations and wall time for schedules.
- [x] **The HAL checks skipped and repeated Sundays, the next weekly occurrence and elapsed snooze across clock corrections.** — Test stopped DS1307, DS3231 lost power, failed probe readback, stale forecast offset, forward/backward DST changes, leap day, midnight and 32-bit millisecond wrap. Preserve the signed-difference timer pattern in [`src/timer_ui.cpp:382–427`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/timer_ui.cpp#L382-L427). Decide whether snooze follows elapsed time across NTP corrections.

<a id="task-18"></a>

### 18 · P1 — Replace forced suspension with acknowledged handoffs

- [x] In [`src/audio_service.cpp:44`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/audio_service.cpp#L44), [`206`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/audio_service.cpp#L206), a suspended task can be in a locked region. [`src/ui/ui_assets.cpp:131`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/ui/ui_assets.cpp#L131) stops services then enters the emulator; [`src/wifi_mode.cpp:1291`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/wifi_mode.cpp#L1291) returns after 15 seconds even without acknowledgement. [`src/control_panel_core.cpp:181`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/control_panel_core.cpp#L181) stops HTTP/mDNS, not necessarily its background provisioning task.
- [x] Define prepare, acknowledged idle, exclusive mode and resume. Workers acknowledge only after releasing locks and closing writes. Include OTA, provisioning, restore, input and sound. On timeout reverse the acquired handoffs and present a retryable error instead of continuing ambiguously.
- [ ] **Board: Host handoffs are covered; exercise provisioning and preview during repeated real launches.** — Exercise cold emulator boot before normal tasks exist, launch during preview, bootstrap in progress, stalled Wi-Fi and repeated exit/re-entry. Verify no simultaneous display owners, no stale button edge, no muted next alarm and correct sample rates. Use 04's transfer ownership rather than a second independent pause flag.

<a id="task-19"></a>

### 19 · P1 — Handle resource exhaustion without a blank screen

- [x] [`src/ui/maclock_state_machine.cpp:126–129`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/ui/maclock_state_machine.cpp#L126-L129) discards task startup results. [`src/minivmac_ArduinoAPI.cpp:814–868`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/minivmac_ArduinoAPI.cpp#L814-L868) creates an event group, two mutexes and a render task without checking each result, then can forcibly delete after about 500 ms. Check every allocation before use, unwind in reverse and return a typed launch failure.
- [ ] **Board: Shutdown is fenced; inject each allocation failure and delay the last hardware frame.** — Use a render-stopped acknowledgement before releasing display, event and buffer resources. Preserve the existing region handoff and independent display/filesystem locks. Test each allocation failing separately and a delayed final frame.
- [ ] **Board: Fifty handoff iterations are not fifty emulator sessions. Record heap, task count and audio after actual launches.** — Run 50 launch/exit cycles with synthetic media and profile heap minima, largest block, task count, render progress and audio restart. Check disk cache reads crossing 4096-byte boundaries and read-after-write against a plain byte-array oracle. Keep upstream edits reproducible.

<a id="task-20"></a>

### 20 · P1 — Reject incomplete touch samples and bad calibration writes

- [x] [`src/FT6336.cpp:55`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/FT6336.cpp#L55), [`104–134`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/FT6336.cpp#L104-L134) reads coordinates without checking transfer status or returned byte counts. [`src/touch.cpp:166`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/touch.cpp#L166) ignores a calibration commit result. Inject address failure, short status, 1–3 of 4 coordinate bytes, rapid release and an EEPROM failure.
- [x] Return a sample result, publish only complete points, bound retries and recover without phantom taps. Keep the last known good calibration if saving fails. Preserve rotary-only startup and separate emulator raw movement.
- [ ] **Board: Synthetic corner and sensor tests pass; verify border and rotary operation with and without the controller.** — Test all four corners, near-degenerate calibration, top border, encoder navigation and absent controller. Cross-check BMP5xx at supported addresses and HTU2x fallback using [`src/weather_service.cpp`](../../../src/weather_service.cpp). Verify invalid readings in the actual optimized firmware: `-ffast-math` can affect floating-point validity checks. Change flags only with evidence.

<a id="task-21"></a>

### 21 · P2 — Measure loop latency before moving work to other cores

- [x] Instrument `MaclockApp::tick`, control-panel request processing, MQTT connect, LVGL flush, media decoding and I²C reads. Count loop gaps and input-to-visible delay with bounded counters, not per-frame serial logging. Record internal heap, PSRAM, largest block and task stack low-water marks separately.
- [ ] **Board: Short simulator samples are available; record all load scenarios on the board.** — Baseline quiet clock, heavy face, slideshow, alarm, backup export, slow browser, offline broker and asset check. Export reads files for CRC then streams them; measure this before redesigning it. Compare p50/p95/p99 and maximum, not just averages.
- [ ] **Board: Measure physical input feedback and audible alarm latency before accepting the targets.** — Proposed initial target: p95 input feedback under 100 ms in normal operation and an audible scheduled alarm within one second in supported clock states. Validate against real hardware before enforcing. Split work into bounded chunks first; move blocking I/O only when measurements justify it. Never move LVGL callbacks to a worker.

[↑ Contents](#contents)

<a id="area-e"></a>

## E. Network and integrations

<a id="task-22"></a>

### 22 · P1 — Separate network readiness from English status text

- [x] [`src/ui/maclock_state_machine.cpp:174–181`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/ui/maclock_state_machine.cpp#L174-L181) gates services on the text prefix “Online” emitted by [`src/wifi_mode.cpp:655–665`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/wifi_mode.cpp#L655-L665). Add a typed phase or readiness flags to [`include/wifi_mode_internal.h`](../../../include/wifi_mode_internal.h) and the public snapshot definition. Preserve the initial forecast/NTP resource exclusion without parsing display text.
- [x] **The real station loop runs with a simulated radio through DHCP, failed geocoding, forecast and NTP, translated status, portal DNS/HTTP, reconnect, rollover and disable.** — Test DHCP complete but initial sync busy, online with weather failure, NTP unavailable, Wi-Fi disabled, portal active, reconnect and translated status. Local controls should not depend indefinitely on a third-party weather service. Keep the station server separate from setup DNS/HTTP.

<a id="task-23"></a>

### 23 · P1 — Define local-control permissions and media provenance

- [x] Document the intended trusted-LAN boundary for [`src/control_panel_routes.cpp`](../../../src/control_panel_routes.cpp) and [`src/control_panel_core.cpp:165`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/control_panel_core.cpp#L165). Separate ordinary clock controls from firmware installation, backup export/restore, disk replacement and credential changes. Decide whether to require a short on-device approval window for sensitive actions; provide rotary access and preserve offline use.
- [x] **Physical approval gates both start and cancellation on pinned builds. Tests cover cancellation at verification and extraction, clean retry and a destination appearing before promotion.** — [`src/control_panel_minivmac.cpp:600–645`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/control_panel_minivmac.cpp#L600-L645) provisions missing media via HTTP; the ROM check is only a minimum size. Prefer user-provided media or a permitted, authenticated source with verified expected content. Make provisioning explicit, cancellable and non-overwriting. Recheck destination ownership immediately before promotion.
- [ ] **Board: Measure weather TLS and OTA memory usage on ESP32-S3. Offline fault fixtures and actual multipart requests with provisioning reserved pass on the host.** — Test with local fixture responses only: unavailable source, interrupted download, unexpected content and user upload during provisioning. Avoid fetching or packaging personal/licensed media in CI. Review plain HTTP geocoding/forecast calls in [`src/wifi_mode.cpp:300`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/wifi_mode.cpp#L300), [`414`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/wifi_mode.cpp#L414) for HTTPS migration and measure TLS memory alongside OTA.

<a id="task-24"></a>

### 24 · P2 — Make MQTT delivery semantics testable

- [x] Map [`src/mqtt_transport.cpp:13`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/mqtt_transport.cpp#L13)'s single inbound slot to [`src/mqtt_message_queue.cpp`](../../../src/mqtt_message_queue.cpp)'s one-current/one-pending policy and [`src/mqtt_service.cpp:295–370`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/mqtt_service.cpp#L295-L370). Verify whether each supported client can deliver multiple callbacks per loop. Do not assume message loss without measuring it.
- [x] **The queue and isolated broker tests cover duplicate and superseded IDs, retained replay, timeout bounds and alarm interruption across rollover.** — Test duplicate IDs, superseded pending messages, reconnect, retained commands, beacon timeout 1/3600 and outside bounds, alarm preemption and resumed remaining time. If callbacks overwrite unprocessed data, use a small bounded FIFO with an explicit overflow result.
- [x] **The repository Mosquitto example passed the loopback integration test: 18 stable entity IDs, retained availability, reconnect, broker last will and cleanup on disable.** — Validate discovery and availability in [`src/mqtt_home_assistant.cpp`](../../../src/mqtt_home_assistant.cpp) against [`example/homeassistant/`](../../../example/homeassistant/). Keep entity IDs stable, document local broker assumptions, distinguish sample settings from deployment guidance and ensure disabled MQTT never delays the clock.

[↑ Contents](#contents)

<a id="area-f"></a>

## F. Editing, rendering and simulator fidelity

<a id="task-25"></a>

### 25 · P1 — Share the project contract

- [x] [`src/control_panel_clockface.cpp:331–348`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/control_panel_clockface.cpp#L331-L348) accepts format and dimensions without all the runtime checks in [`src/ui/clock_view_custom.cpp:1–7`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/ui/clock_view_custom.cpp#L1-L7), [`829–846`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/ui/clock_view_custom.cpp#L829-L846). A 304×224 face with missing objects or unsupported version can save but fail to render. Add a common C++ non-rendering validator used by save, select, import and runtime.
- [x] Publish fixtures for version 1, 32,768 JSON bytes, 64 objects, 32 dynamic texts and 8 dynamic images; test each limit and limit+1. Keep the loading-screen subset distinct, including module templates, offsets and project audio. Check missing files and unsupported placeholders in [`scripts/audit_littlefs_assets.mjs`](../../../scripts/audit_littlefs_assets.mjs) instead of silently skipping unknown templates.
- [x] **All 15 projects round-trip in the simulator. Installed projects check the requested language; writes check all five. The editor and native fixtures cover UTF-8 limits, literal loading labels and variant timing; Chrome checks randomized weather images and a missing module pixel by pixel.** — Mirror diagnostics in the editor with layer ID and field. Test all 15 tracked projects plus invalid fixtures through editor, firmware validator and simulator. Preview parity cases: 12/24 hour, seconds, five languages, missing modules, random images, weather and long labels.

<a id="task-26"></a>

### 26 · P2 — Reduce web coupling without changing the Macintosh UI

- [x] **Eleven panes and dedicated composables isolate polling and transfers. Project serialization, decoded previews, draft images and save acknowledgements now have a separate owner.** — After 09–10, split the 2,628-line [`web/control-panel/src/App.vue`](../../../web/control-panel/src/App.vue) by behavior: draft persistence, status polling, transfer progress, then individual panel windows. Keep the existing API layer and single-file gzip output. Extract project serialization and asset bookkeeping from [`FaceEditor.vue`](../../../web/control-panel/src/face_editor/FaceEditor.vue) before changing drawing code.
- [x] Replace overlapping interval fetches with single-flight polling and cancellation on unmount. Avoid a full settings, disk and photo refresh after unrelated saves. Measure request count for one edit and opening appearance with 13 faces; bound concurrent metadata requests or return a lightweight catalog.
- [x] **The isolated Chrome test covers keyboard-only restore and error recovery plus the launcher and 14 windows at 320 and 360 px in five languages with reduced motion. Before/after sizes are in [the measurements](../../OPTIMIZATIONS.md).** — Verify keyboard-only operation, focus return, Escape, mobile viewport, modal traps, translated overflow, reduced motion and error recovery. Record gzip header size and firmware size before and after each split. Avoid adding a runtime framework for state that fits local composables.

<a id="task-27"></a>

### 27 · P2 — Make visual regressions visible

- [x] Use the framebuffer already produced by [`CMakeLists.txt:338`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/CMakeLists.txt#L338). Its current pass expression checks RTC text, not pixels. Freeze time, random seed, locale, peripherals and input; assert viewport position, non-empty required regions and selected reference crops rather than every animated pixel.
- [ ] **Board: Framebuffer crops pass; compare rotation and colors on the physical TFT.** — Cover boot fallback, custom/legacy loading, 13 faces, language expansion, night dimming, alarm overlay, MQTT interruption and representative screensavers from [`src/ui/screensavers/`](../../../src/ui/screensavers/). Test repeated face changes and stale image caches. Review real TFT colors and rotation separately.
- [x] **All 95 settings screenshots were generated twice from identical headless fixtures. Tests compare every frame and check that all five manuals link current pages.** — Generate documentation screenshots with [`scripts/capture_manual_localized.py`](../../../scripts/capture_manual_localized.py) from the same deterministic states. Check local links and images in all five manuals. Keep generated screenshots out of unrelated development diffs.

<a id="task-28"></a>

### 28 · P1 — Close host/device behavioral gaps

- [ ] **Windows: Validate the full case-conflict and restart matrix on Windows as well as macOS.** — [`desktop/src/storage_compat.cpp:1004`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/desktop/src/storage_compat.cpp#L1004) only renames an overlay source, and removes the destination deletion marker before rename succeeds. Test source-only, overlay-only and mixed directories, failed rename, case conflicts and recreate-after-delete across restart. Keep source assets immutable; implement copy-on-write plus correct origin markers or document a deliberate unsupported operation.
- [x] **Loopback multipart tests exercise invalid names, collisions, aborts, late cancellation, size limits, targeted write failures, recovery and retry. Firmware activation stays confined to the fake SDK.** — [`desktop/src/network_compat.cpp:530–548`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/desktop/src/network_compat.cpp#L530-L548) emits start/write/end on its normal multipart path. Add deterministic abort events and write faults. Run 02–07 against this seam rather than relying solely on browser success.
- [x] [`desktop/src/freertos_compat.cpp:64–99`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/desktop/src/freertos_compat.cpp#L64-L99), [`124–186`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/desktop/src/freertos_compat.cpp#L124-L186) registers host threads; self-delete exits via exception and completed records can persist until shutdown. Count outstanding tasks across repeated short workers. Reap only after completion and safe handle retirement; verify no growth, double joins or shutdown hangs. Keep host cooperative suspension distinct from hardware preemption.

[↑ Contents](#contents)

<a id="area-g"></a>

## G. Delivery and long-term structure

<a id="task-29"></a>

### 29 · P1 — Build a fast regression gate

- [x] Extend [`.github/workflows/release.yml`](../../../.github/workflows/release.yml) or add shared validation for pull requests and pushes. Run Python packaging tests, tracked asset audit, web i18n and production build before expensive firmware packaging. Preserve tag-only publishing. Include data, scripts and tests in relevant desktop path filters.
- [x] Upgrade [`scripts/check_control_panel.sh`](../../../scripts/check_control_panel.sh) from literal whitespace matches and ZIP `strings` to parsed JSON and ZIP entry/CRC checks. Run against an isolated headless simulator with a temporary profile, controlled network dependencies, readiness check and teardown. Keep the existing three CTest cases.
- [x] **The release job emits a Markdown summary and JSON artifact with firmware digest changes, partition margin and asset deltas. A missing baseline is explicit.** — Add independent native tests for commands, storage planning and time logic. Require failure evidence for each bug before fixing. Report generated assets, application slot margin and binary changes as build artifacts, not committed binaries.

<a id="task-30"></a>

### 30 · P1 — Make builds reproducible and media-safe

- [x] [`prepare.sh:5–15`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/prepare.sh#L5-L15) disables certificate verification and skips work whenever the generated directory exists. Require verified upstream bytes, extract and patch in a temporary location and publish only on success. Fingerprint archive, ordered patches and generation settings. Detect stale or partial trees without automatically deleting local work.
- [x] **Offline fixtures cover missing, interrupted and corrupt downloads, extraction failure, retries, stale patches and a second run from a different directory.** — Test preparation twice, failed extraction, changed patch, wrong working directory and missing archive. Resolve the download path relative to the script root. Preserve the no-media preparation behavior.
- [x] **Firmware and desktop jobs compare embedded headers and record dependency evidence. A clean offline install, incremental build and local macOS/ESP32 outputs matched; Windows execution remains separate.** — Review floating library ranges in [`platformio.ini:32–41`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/platformio.ini#L32-L41) and CMake FetchContent inputs. Record effective versions on release, update deliberately and compare desktop/ESP32 dependency differences. In [`scripts/build_control_panel.py`](../../../scripts/build_control_panel.py), use lockfile content rather than timestamp alone for dependency freshness. Check clean and incremental builds produce matching embedded content.
- [x] Separate tracked release audit from local filesystem-image audit. Report ignored metadata such as Thumbs.db with an actionable diagnostic; exclude operating-system debris from staged images, not by silently deleting user files. Keep explicit local ROM/disk inclusion distinct from release packaging.

<a id="task-31"></a>

### 31 · P1 — Correct the operating notes

- [x] Reconcile [`AGENTS.md`](../../../AGENTS.md), [`BUILD.md`](../../../BUILD.md), [`docs/ARCHITECTURE.md`](../../../docs/ARCHITECTURE.md) and manuals with [`partitions.csv`](../../../partitions.csv), [`prepare.sh`](../../../prepare.sh), [`src/ui/maclock_state_machine.cpp`](../../../src/ui/maclock_state_machine.cpp) and [`src/minivmac_ArduinoAPI.cpp`](../../../src/minivmac_ArduinoAPI.cpp). Correct the single-slot claim, preparation downloads, unconditional emulator default, old lock names and “no automated test suite.” Distinguish the startup diagnostic actually implemented from legacy expectations.
- [x] Publish one operation matrix: firmware-only USB, filesystem USB, full OTA, asset refresh, manual firmware, configuration restore and factory reset. For each, specify files touched, credentials retained, reboot, rollback boundary and required backup. Update the manual's resume promise to match verified behavior.
- [ ] **Board: Recovery order is documented; run the walkthrough on a spare board.** — Document a non-destructive recovery order: inspect status and version, export accessible data, isolate missing assets, attempt appropriate repair, use destructive recovery only by explicit choice. Walk through with a clean simulator profile and a spare board.

<a id="task-32"></a>

### 32 · P2 — Extract modules at tested boundaries

- [x] **Archive, OTA, UI, Wi-Fi and MQTT sources compile separately. Regression tests guard the compilation boundaries.** — [`src/maclock_app.cpp:1108–1125`](https://github.com/fensoft/maclock/blob/6869594b5264bd9ec15529a58e81a23013c088d0/src/maclock_app.cpp#L1108-L1125) includes 18 UI implementation fragments. [`src/update_service.cpp`](../../../src/update_service.cpp) and archive/MQTT code also use combined sources. Several Wi-Fi files, including [`src/wifi_weather.cpp`](../../../src/wifi_weather.cpp) and [`src/wifi_station_task.cpp`](../../../src/wifi_station_task.cpp), are placeholders while logic lives in [`src/wifi_mode.cpp`](../../../src/wifi_mode.cpp). File count overstates isolation.
- [x] **AlarmMinute shares a pure scheduling decision between preview and delivery. Project, asset and release policies and the Wi-Fi units are separate.** — First extract pure project validation (25), alarm occurrence policy (11), storage decisions (01/06) and release compatibility (16). Give each one owner and a small header; compile exactly once on both targets. Then move weather parsing and station coordination into their existing units.
- [x] **UI, preview and HTTP callbacks carry their owners. [Navigation tests](../../../tests/navigation_test.cpp) and [LVGL fixtures](../../../desktop/src/visual_fixtures.h) verify back, cancel, save, interrupted drafts and preview ownership after reload.** — Replace active-service globals and state macros incrementally with explicit context passed to callbacks. Split state transitions from view construction only after transition tests cover back, cancel, save and interruption. Keep [`src/main.cpp`](../../../src/main.cpp) thin. Do not combine source reorganization, behavior changes and dependency upgrades in one review.

## Execution and release gates

| Milestone | Work | Exit decision |
|---|---|---|
| Preservation patch | 01 immediate stopgap, 02, 04, 05, 08, 09; start 29 and 31 | Failed transfers preserve prior content, retry works, preference and clone tests pass. Document unresolved restore/OTA limitations. |
| Safe authoring and restore | 03, 06, 07, 10, 25, 28 | Fresh-device round trip and fault injection pass. No missing project silently accepted. |
| Reliable clock | 11, 17–22, 24 | Delivery policy recorded, handoffs acknowledged, measured latency and resource evidence available. |
| Recoverable distribution | 01 durable ownership, 12–16, 23, 29–31 | Coherent rollback with offline recovery; no personal media in release; CI exercises production parser. |
| Sustainable changes | 26, 27, 32 | Visual and API baselines preserved; size and peak memory compared; independent builds pass. |

These are dependency groups, not calendar estimates. The largest uncertainty is the peak free space needed to keep old and new content on one partition. Prototype that with realistic synthetic disk occupancy before committing to a storage design. If capacity is inadequate, retain the stopgap and refuse unsafe changes; do not silently fall back to in-place destructive replacement.

### Commands for future implementation reviews

Run from the root, selecting applicable gates. Use the existing Python environment and project setup. Only prepare Mini vMac when needed. Use a disposable profile for tests that reset state.

```sh
. ~/Dev/iot/.venv/bin/activate
source postactivate
node scripts/audit_littlefs_assets.mjs
(cd web/control-panel && npm ci && npm test && npm run i18n:check && npm run build)
cmake --preset macos-debug
cmake --build --preset macos-debug
ctest --preset macos-debug --output-on-failure
export MACLOCK_SIMULATOR="$PWD/build/macos-debug/Maclock Simulator.app/Contents/MacOS/Maclock Simulator"
test -x "$MACLOCK_SIMULATOR" || exit 1
python -B -m unittest discover -s tests -v
for probe in tests/runtime/*.sh; do sh "$probe" || exit 1; done
pio run -e lolin_s3
pio run -e lolin_s3 -t buildfs
```

Use the equivalent `windows-ucrt64-debug` preset on Windows. Use `~/.platformio/penv/bin/pio` if needed. Run firmware compilation for code changes and buildfs for data, partition or lookup changes after audit. A build does not authorize or perform a device upload. Do not publish a local filesystem image as a release asset.

### Hardware evidence to attach to a release candidate

| Exercise | Fault or variation | Pass condition |
|---|---|---|
| Cold boot | Offline; no touch; bad RTC; failed mount | Useful status and safe fallback, no formatting or false time confirmation |
| Input/display | Four corners, rotary, long labels, night wake | Correct logical coordinates and no unintended command on wake |
| Alarm/audio | Simultaneous alarms; transfer abort; timer conflict | Agreed policy observed, audio returns, no stuck mute |
| Media writes | Short write, near-full volume, cancelled replacement | Prior committed bytes intact and cleanup retryable |
| Restore | Cut power at each commit phase using dummy media | Old or new complete configuration, never a mixture |
| OTA | Bad ZIP tail, lost Wi-Fi, reboot before confirmation, newer release appears | Pinned target or safe rollback; unchanged user-file hashes |
| Emulator | Direct boot and menu launch, repeated exit, dummy disk writes | Correct display/audio handoff, data persists, task count stabilizes |
| Long run | 24-hour soak plus simulated millisecond wrap and time jumps | No progressive resource loss, stuck update or duplicate reminders |

Record firmware revision, board, peripheral set, initial free space, operation, injected failure, observed recovery and final hashes. Preserve logs without passwords or personal media. A simulator pass is not a substitute for flash, codec, I²C or multicore evidence.

**Not recommended now:** a new filesystem partition, a rewrite in another framework, concurrent LVGL and Mini vMac, mass dependency upgrades or optimization based on file size alone. The most valuable change is to make the current system safe when an ordinary operation stops halfway.

[↑ Contents](#contents)
