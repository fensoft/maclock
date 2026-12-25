"""Sample Maclock's read-only diagnostics. No hardware commands or uploads."""
import argparse
from datetime import datetime, timezone
from http.client import HTTPException
import json
from pathlib import Path
import time
from urllib.parse import urlsplit
from urllib.request import build_opener, HTTPRedirectHandler, ProxyHandler


class TargetExited(RuntimeError):
    """The supervised simulator cannot recover on a later sample."""
    def __init__(self, code):
        super().__init__(f"Simulator exited unexpectedly: {code}")
        self.code = code


class NoRedirect(HTTPRedirectHandler):
    def redirect_request(self, *args):
        return None


def runtime_url(origin):
    parts = urlsplit(origin)
    if (parts.scheme not in ("http", "https") or not parts.hostname or parts.username is not None
            or parts.path not in ("", "/") or parts.query or parts.fragment):
        raise ValueError("Supply the device origin without credentials or path")
    return origin.rstrip("/") + "/api/diagnostics/runtime"


def sample(url, opener):
    with opener.open(url, timeout=5) as response:
        payload = response.read(65537)
    if len(payload) > 65536:
        raise ValueError("Oversized diagnostics")
    data = json.loads(payload)
    if not isinstance(data, dict):
        raise ValueError("Expected a JSON object")
    return {key: data[key] for key in
            ("uptimeMs", "target", "unit", "latency", "heapBytes", "tasks", "stackLowBytes")
            if key in data}


def profile(directory, seconds, interval, read, *, clock=time.monotonic, sleep=time.sleep):
    if interval < 1 or seconds < 0:
        raise ValueError("Expected positive interval and nonnegative duration")
    directory.mkdir(parents=True, exist_ok=False)
    report = dict(attempts=0, successes=0, failures=0, restarts=0, missedIntervals=0,
                  durationSeconds=0, intervalSeconds=interval, worstMaxUs={},
                  lowestLargestBytes={}, interrupted=False)
    start = clock()
    due = 0
    previous = None
    with (directory / "samples.jsonl").open("x", encoding="utf-8") as rows:
        try:
            while True:
                sleep(max(0, start + due - clock()))
                row = {"utc": datetime.now(timezone.utc).isoformat(),
                       "elapsedSeconds": round(clock() - start, 3)}
                try:
                    data = read()
                    uptime = data["uptimeMs"]
                    if (data["unit"] != "us" or data["target"] not in ("desktop", "esp32")
                            or not isinstance(uptime, int) or uptime < 0):
                        raise ValueError("Invalid diagnostics")
                    maxima = {key: int(value["max"]) for key, value in data["latency"].items()
                              if value["count"]}
                    blocks = {key: int(value["largest"]) for key, value in
                              data.get("heapBytes", {}).items()}
                    if previous is not None and uptime < previous:
                        # A short forward difference modulo 2^32 is a wrap, not a reset.
                        if (uptime - previous) % 2**32 > 2**31:
                            report["restarts"] += 1
                    previous = uptime
                    for key, value in maxima.items():
                        worst = report["worstMaxUs"]
                        worst[key] = max(worst.get(key, 0), value)
                    for key, value in blocks.items():
                        low = report["lowestLargestBytes"]
                        low[key] = min(low.get(key, value), value)
                    if "hostRssBytes" in data:
                        report["peakHostRssBytes"] = max(report.get("peakHostRssBytes", 0),
                                                         int(data["hostRssBytes"]))
                    report["successes"] += 1
                    row["metrics"] = data
                except TargetExited as error:
                    report["failures"] += 1
                    report["exitCode"] = error.code
                    row.update(error="TargetExited", exitCode=error.code)
                except (OSError, HTTPException, ValueError, KeyError, TypeError, AttributeError) as error:
                    report["failures"] += 1
                    row["error"] = type(error).__name__
                row["elapsedRequestMs"] = round((clock() - start - row["elapsedSeconds"]) * 1000)
                rows.write(json.dumps(row, separators=(",", ":")) + "\n")
                rows.flush()
                report["attempts"] += 1
                if "exitCode" in report or due >= seconds:
                    break
                due += interval
                while due < seconds and due < clock() - start:
                    due += interval
                    report["missedIntervals"] += 1
                due = min(seconds, due)
        except KeyboardInterrupt:
            report["interrupted"] = True
    report["durationSeconds"] = round(clock() - start, 3)
    (directory / "summary.json").write_text(json.dumps(report, indent=2) + "\n")
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--url", type=runtime_url, default="http://127.0.0.1:8088")
    parser.add_argument("--seconds", type=int, default=86400)
    parser.add_argument("--interval", type=int, default=60)
    parser.add_argument("--out", type=Path, default=Path("build") / time.strftime("profile-%Y%m%d-%H%M%S"))
    args = parser.parse_args()
    opener = build_opener(NoRedirect(), ProxyHandler({}))
    result = profile(args.out, args.seconds, args.interval, lambda: sample(args.url, opener))
    print(args.out, json.dumps(result, indent=2))
    if result["interrupted"] or result["failures"] or result["restarts"]:
        raise SystemExit(1)
