# Mini vMac performance probes

Run `sh tests/runtime/emulator.sh` from the repository root. It builds the
production disk reader at three cache limits against a synthetic 64 KiB disk,
checks every returned sector, then checks the 4 KiB fallback on allocation
failure. It does not open a ROM or user disk.

| PSRAM limit per open file | Sequential reads / bytes | Scattered reads / bytes |
|---|---:|---:|
| 4 KiB (inline only) | 16 / 65536 | 128 / 524288 |
| 8 KiB | 9 / 65536 | 128 / 524288 |
| 16 KiB (default) | 5 / 65536 | 128 / 524288 |

These are filesystem calls and bytes, not ESP32 timings. Both traces request
128 sectors of 512 bytes, in order or with stride 37 modulo 128. A contiguous
miss expands the read window; a seek returns to 4 KiB reads even if the buffer
is already allocated. The inline fallback is retained. For device comparison
build with `-DMINIVMAC_PROFILE` and `-DMINIVMAC_CACHE_KIB=4`, `8` or `16`;
compare the serial cache misses, filesystem bytes and emulation lag for the
same workload.

## PCM

Run `sh tests/runtime/pcm.sh` to exercise the queue feedback dead band.
The existing Mini vMac timing governor samples the minimum pre-enqueue depth
each second. It adds one emulated tick if the queue dipped below one block,
or delays a tick if the minimum was at least four blocks. No sample-rate
change or blocking send is required. With profiling enabled, compare qmin
(before send), qmax (after send), dropped frames, and underruns. An underrun
here is one continuous receive timeout episode of at least 35 ms after data
has flowed, not a measured analog dropout; the I2S DMA may still have data.
