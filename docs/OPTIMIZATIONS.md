# Optimization measurements

Short comparison of macOS Debug simulator builds, baseline `a378842` and
`5b91dbc`. These numbers describe the clock view, not Mini vMac or the
physical ESP32-S3. They are not a 24-hour endurance result.

Two isolated headless instances ran concurrently with the same 13 stock
faces, two loading screens, empty settings, synthetic disk and ROM, floppy
inserted, no external HTTP services and separate loopback ports. After
startup and a 2-second warmup, request the status and the Appearance
catalog, then take two runtime snapshots 16 seconds apart.

| Observation | Before | After |
|---|---:|---:|
| Appearance HTTP requests | 17 | 1 |
| Appearance response bodies (bytes, no headers) | 53,162 | 595 |
| Status body (bytes) | 1,026 | 763 |
| Loop iterations per second | 801.7 | 210.9 |
| Instrumented I²C operations per second | 55.1 | 36.0 |

The baseline reads both project lists plus each JSON; the new version uses
`/api/appearance/catalog`. Counter rates are differences in `latency.tick.count`
and `latency.i2c.count` divided by elapsed uptime. They measure scheduling
and sensor work, not CPU utilization, energy savings or touch latency.
For longer observations use [the profiling tool](runtime-profiling.md).

The host disk trace in `tests/runtime/emulator.sh` reads 64 KiB sequentially
in 16, 9 and 5 filesystem reads with 4, 8 and 16 KiB cache limits respectively.
All three configurations use 128 reads in the scattered trace. These are
operation counts, not measured hardware speedups. [DMA](DMA.md) remains
opt-in pending real board testing.

## Control panel extraction and size

Recorded from the Node header generator and PlatformIO's `lolin_s3` flash
usage summary at each commit and its direct parent. These are bytes; linked
flash usage is not the padded firmware file size reported by release packaging.

| Change | Parent → commit | Gzip before → after | Flash before → after |
|---|---|---:|---:|
| Polling and transfer composables | `e42e95f` → `cafcc7b` | 94,603 → 95,826 | 2,632,883 → 2,634,099 |
| Eleven Vue window bodies | `439b3d8` → `d9cd1f9` | 93,594 → 94,830 | 2,646,903 → 2,648,135 |
| Editor asset bookkeeping | `6954144` → `62233d9` | 97,735 → 97,909 | 2,624,379 → 2,624,555 |

The changes include behavior fixes as well as file splits. Compare within
each row rather than attributing intervening firmware changes to the panel.
For the keyboard, translated mobile layout and reduced-motion checks see
[the isolated browser test](../BUILD.md#isolated-browser-checks).
