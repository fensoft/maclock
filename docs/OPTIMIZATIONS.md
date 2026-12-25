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
