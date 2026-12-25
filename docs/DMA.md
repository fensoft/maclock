# Optional LCD DMA experiment (ESP32-S3)

The default firmware uses the synchronous display path. For a test build
only, add `-DMACLOCK_LVGL_DMA=1` to the existing lolin_s3 build flags.
Compile from a clean build directory. Never use a filesystem upload to
test this flag.

The experiment needs two 304 × 16 RGB565 DMA-capable strips (19,456 bytes
total, internal memory). Allocation failure or a false initialization result
keeps the normal path. TFT_eSPI 2.5.43 on S3 uses ESP_ERROR_CHECK when
initializing the SPI bus and device, so bus conflicts or driver errors can
abort instead of returning false. Do not enable this on an unverified board.

Compare the same clock, seconds-hand animation, photo transitions, alarm
and emulator entry/exit in both builds. Check RGB ordering, top offset,
border, tearing and stale strips after returning. Compare p95 loopGap and
inputToFlush, not just flush time: submitting a DMA strip is not the same
as completing the transfer. Record minimum internal heap and largest block
for each build. The host mock checks handoff order only, not SPI timing.
