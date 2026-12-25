// Station-only, read-only snapshot. No request URLs, credentials or filenames.
static void send_runtime_metrics(ControlPanelService &panel)
{
    using namespace runtime_metrics;
    static const char *const names[] = {
        "tick", "loopGap", "inputToFlush", "httpPoll", "mqttConnect", "flush",
        "audioDecode", "imageDecode", "i2c", "archiveFileCrc", "archiveStream", "render"};
    static_assert(sizeof(names) / sizeof(names[0]) == static_cast<size_t>(Metric::Count),
                  "Each runtime metric needs a name");
    JsonDocument document;
    document["uptimeMs"] = millis();
    document["unit"] = "us";
    JsonObject latency = document["latency"].to<JsonObject>();
    for (size_t i = 0; i < static_cast<size_t>(Metric::Count); ++i)
    {
        const auto distribution = snapshot(static_cast<Metric>(i));
        JsonObject row = latency[names[i]].to<JsonObject>();
        row["count"] = distribution.count;
        row["p50"] = distribution.percentile(50);
        row["p95"] = distribution.percentile(95);
        row["p99"] = distribution.percentile(99);
        row["max"] = distribution.maximum;
    }
#if defined(ARDUINO_ARCH_ESP32) && !defined(MACLOCK_LOCAL)
    document["target"] = "esp32";
    document["tasks"] = uxTaskGetNumberOfTasks();
    static const char *const task_names[] = {
        "loop", "input", "audio", "wifi", "render", "emulatorAudio"};
    static_assert(sizeof(task_names) / sizeof(task_names[0]) == static_cast<size_t>(Task::Count),
                  "Each runtime task needs a name");
    uint32_t low[static_cast<size_t>(Task::Count)];
    auto &data = counters();
    portENTER_CRITICAL(&data.mux);
    memcpy(low, data.stack_free, sizeof(low));
    portEXIT_CRITICAL(&data.mux);
    for (size_t i = 0; i < static_cast<size_t>(Task::Count); ++i)
        if (low[i])
            document["stackLowBytes"][task_names[i]] = low[i];
    const auto heap = [&](const char *name, const HeapTrend &trend)
    {
        JsonObject row = document["heapBytes"][name].to<JsonObject>();
        row["free"] = trend.available;
        row["minimum"] = trend.minimumFree;
        row["largest"] = trend.largest;
        row["lowestLargest"] = trend.lowestLargest;
        row["largestDelta"] = trend.largestDelta();
        row["fragmentationPermille"] = trend.fragmentationPermille();
        row["peakFragmentationPermille"] = trend.peakFragmentation;
        row["samples"] = trend.count;
        row["sampleAgeMs"] = uint32_t(millis() - trend.sampledAt);
    };
    heap("internal", heapTrend(false));
    heap("psram", heapTrend(true));
#else
    document["target"] = "desktop";
#endif
    if (document.overflowed())
        send_result(panel, false, "Diagnostics unavailable", 503);
    else
        send_json(panel, document);
}
