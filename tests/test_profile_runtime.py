import json
from pathlib import Path
import tempfile
import unittest

from scripts.profile_runtime import TargetExited, profile, runtime_url


class RuntimeProfileTests(unittest.TestCase):
    def run_profile(self, seconds, read):
        now = [0]
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "capture"
            summary = profile(path, seconds, 60, read, clock=lambda: now[0],
                              sleep=lambda delay: now.__setitem__(0, now[0] + delay))
            self.assertEqual(json.loads((path / "summary.json").read_text()), summary)
            rows = (path / "samples.jsonl").read_text().splitlines()
            self.assertEqual(len(rows), summary["attempts"])
            with self.assertRaises(FileExistsError):
                profile(path, 1, 60, read)
        return summary

    def test_day(self):
        def read():
            return {"target": "desktop", "unit": "us", "uptimeMs": 60000,
                    "latency": {"tick": {"count": 2, "p95": 20, "max": 33}}}
        summary = self.run_profile(86400, read)
        self.assertEqual(summary["successes"], 1441)
        self.assertEqual(summary["worstMaxUs"]["tick"], 33)
        self.assertEqual(summary["durationSeconds"], 86400)

    def test_early_exit_keeps_partial_summary(self):
        samples = iter([1000, 2048, None])

        def read():
            rss = next(samples)
            if rss is None:
                raise TargetExited(17)
            return {"target": "desktop", "unit": "us", "uptimeMs": rss,
                    "latency": {}, "hostRssBytes": rss}

        summary = self.run_profile(86400, read)
        self.assertEqual(summary["successes"], 2)
        self.assertEqual(summary["failures"], 1)
        self.assertEqual(summary["attempts"], 3)
        self.assertEqual(summary["durationSeconds"], 120)
        self.assertEqual(summary["exitCode"], 17)
        self.assertEqual(summary["peakHostRssBytes"], 2048)

    def test_outage_and_restart(self):
        samples = iter([123000, None, 200, 60400])
        def read():
            uptime = next(samples)
            if uptime is None:
                raise TimeoutError("network")
            return {"target": "esp32", "unit": "us", "uptimeMs": uptime,
                    "heapBytes": {"internal": {"largest": uptime}}, "latency": {}}
        summary = self.run_profile(180, read)
        self.assertEqual(summary["failures"], 1)
        self.assertEqual(summary["restarts"], 1)
        self.assertEqual(summary["lowestLargestBytes"]["internal"], 200)

    def test_only_diagnostics(self):
        self.assertEqual(runtime_url("http://127.0.0.1:8088/"),
                         "http://127.0.0.1:8088/api/diagnostics/runtime")
        for value in ["file:///etc", "http://a:b@host", "http://host/other", "http://host?q=1"]:
            with self.assertRaises(ValueError):
                runtime_url(value)
