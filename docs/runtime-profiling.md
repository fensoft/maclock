# Runtime profile

### Weather and OTA memory check (hardware only)

On the same ESP32-S3 build, collect an idle baseline and separate runs for
a cold geocoding/forecast handshake, an OTA release check, and a release
check while weather retries are due. Use fresh boots and the same network
and display settings. Record free and largest internal/PSRAM blocks, stack
low-water marks, connection outcomes, and recovery after each request.
Use serial instrumentation during the handshake: the control panel may
stop serving while OTA owns the network, so before/after HTTP samples
alone cannot establish the peak. Do not start a firmware install or use
the simulator heap as evidence of device memory headroom.


On a connected station or isolated simulator, GET `/api/diagnostics/runtime`
returns a read-only JSON snapshot. It contains no paths, credentials, or
payloads. For example, with the control panel's origin in `MACLOCK_URL`:

```sh
curl -fsS "$MACLOCK_URL/api/diagnostics/runtime" |
    jq '{target,uptimeMs,tasks,heapBytes,stackLowBytes,latency}'
```

All durations are microseconds. Count and max are exact until the 32-bit
count saturates; p50, p95 and p99 are bounded histogram estimates rounded
up to a bucket edge and capped at the observed maximum. Zero samples mean
unobserved, not instant. Use a fresh boot for each comparison. Do not
subtract percentiles. The diagnostic request itself is included on the
*next* poll.

- `loopGap` measures start-to-start and `tick` measures loop work. Synchronous
  emulator sessions are excluded. `render` counts emulator region draws.
- `inputToFlush` is a proxy: oldest pending sampled button, touchscreen
  press or observed encoder change through the next complete LVGL flush.
  Coalesced events count once. Unrelated redraws can complete the sample;
  this does not measure optical panel latency or sound.
- `httpPoll` includes idle server polls and synchronous upload cleanup. Inspect
  max as well as percentiles. Compare `archiveFileCrc` (per file, also used
  for import verification) with `archiveStream` (per export).
- `mqttConnect` includes setup and synchronous subscriptions; desktop
  asynchronous connection completion is not measured. `imageDecode` covers
  explicit preload and upload validation, not all LVGL-internal decodes.
  `audioDecode` is one MP3 decoder step. `i2c` covers register, touch,
  RTC and weather reads, including driver overhead.
- On ESP32 only, heap snapshots separate internal byte-addressable memory
  and PSRAM (current free, historical minimum free, current largest block).
  Task count is instantaneous. Stack low-water samples are in bytes, taken
  by each worker at most every 30 seconds or on emulator worker exit.

## Comparison protocol

Use the same build, disposable storage and input sequence. Capture a quiet
clock and separate runs with the heaviest face, slideshow, scheduled alarm,
backup export, slow browser, offline broker and asset check. Record the
build, target, elapsed time, sample counts, p50/p95/p99 and maximum. Repeat
with synthetic emulator media for 50 launches, checking task count, largest
block, render count and clock audio restart after each exit. Never use a
personal ROM or disk for fault injection.

The initial normal-operation goals are p95 feedback under 100 ms and an
audible alarm within one second. Validate with a physical display and audio
capture before enforcing either goal. Desktop numbers are not board evidence.
Run `sh tests/runtime/metrics.sh` for deterministic percentiles, saturation,
concurrent updates, coalescing and microsecond wrap.

## Linked firmware, without a board

After `pio run -e lolin_s3`, run
`python3 scripts/firmware_memory.py > build/linked-memory.md`.
An optional positional argument selects another build directory containing
both `firmware.elf` and `firmware.map`. Use `--prefix /path/to/xtensa-esp-elf-`
for a custom toolchain. The report checks output section addresses and sizes
against the map and ranks the eight largest symbols per section. The DRAM
subtotal excludes debug metadata and dummy mapping windows. It does not
include allocations made at boot or show the largest available heap block.

## Heap trends

The clock loop samples internal memory and PSRAM once a minute, before the
HTTP request allocates its JSON document. The simulator does not imitate ESP
heap statistics. Compare `largestDelta` (bytes since first sample),
`lowestLargest` (smallest sampled maximum block) and `free` alongside
`sampleAgeMs`. `fragmentationPermille` is 1000 × (free − largest) / free,
reported as zero if no memory is available; check free bytes first. Separate
physical heaps can also increase this ratio. Compare like-for-like workloads;
the ratio alone neither proves fragmentation nor identifies a leak.

## 24-hour soak

For a standalone desktop run, export `MACLOCK_SIMULATOR` as in
[BUILD.md](../BUILD.md), then run from the project root:

```sh
python3 -B -m scripts.soak_simulator --out build/soak-day
```

This launches a headless clock with its own temporary volume, tracked assets,
dummy emulator media, an ephemeral loopback port and blocked external HTTP.
It does not use or stop the interactive simulator. Use a new output directory
each time. Keep the computer awake. A short rehearsal uses
`--seconds 20 --interval 2`. On macOS/Linux each successful row also reports
`hostRssBytes`, resident process memory, **not** ESP32 RAM or free heap.
The summary records peak sampled RSS. If the simulator exits during
sampling, the partial summary includes its exit code and the failing sample
instead of waiting for the rest of the day. The runner stops its child after
the last sample. Missed intervals, restarts,
failures or interruption produce a nonzero exit. A samples file alone is
not evidence that the full run completed.

### Existing process or device

Run `python3 scripts/profile_runtime.py --url http://maclock.local` on a host
that stays awake on the device's network. Default: one sample per minute for
24 hours. Omit the URL for the local simulator. Use `--seconds 10 --interval 2`
for a smoke test. Each run creates a new directory under `build/`; `--out`
can choose a different, non-existing directory. Nothing is scheduled in the
background. Ctrl+C preserves completed samples and writes a partial summary.

`samples.jsonl` contains time-stamped snapshots, including cumulative histogram
estimates and request duration. `summary.json` reports missed intervals, failed
requests, detected restarts, worst maxima and the smallest observed largest
blocks. A normal uptime counter wrap is not a restart. No readings during
Mini vMac or offline use are counted as successful. The process returns a
nonzero status on request failures, restarts or manual interruption.
