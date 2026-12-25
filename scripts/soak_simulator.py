"""Run with python -m scripts.soak_simulator; never mount an interactive profile."""
import argparse
from http.client import HTTPException
import json
import os
from pathlib import Path
import shutil
import socket
import subprocess
import tempfile
import time
from urllib.request import build_opener, ProxyHandler

from scripts.profile_runtime import NoRedirect, TargetExited, profile, runtime_url, sample

ROOT = Path(__file__).resolve().parents[1]


def prepare_data(directory):
    directory.mkdir(exist_ok=False)
    tracked = subprocess.check_output(["git", "ls-files", "-z", "--", "data"], cwd=ROOT)
    for name in tracked.decode("utf-8").split("\0"):
        if not name:
            continue
        path = Path(name).relative_to("data")
        if path.suffix.lower() in {".dsk", ".rom"} or path.name.startswith("._"):
            continue
        target = directory / path
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(ROOT / name, target)
    for name in ("vMac.ROM", "disk1.dsk"):
        (directory / name).write_bytes(b"fixture")


def soak(executable, output, seconds, interval):
    if output.exists():
        raise FileExistsError(output)
    if seconds < 0 or seconds > 2_000_000 or interval < 1:
        raise ValueError("Invalid duration or polling interval")
    with tempfile.TemporaryDirectory(prefix="maclock-soak-") as tmp:
        root = Path(tmp)
        prepare_data(root / "data")
        with socket.socket() as sock:
            sock.bind(("127.0.0.1", 0))
            port = sock.getsockname()[1]
        url = runtime_url(f"http://127.0.0.1:{port}")
        opener = build_opener(NoRedirect(), ProxyHandler({}))
        # Block external weather, release and media requests in the child.
        env = {k: v for k, v in os.environ.items() if not k.startswith("MACLOCK_TEST_")}
        env.update(http_proxy="http://127.0.0.1:1", https_proxy="http://127.0.0.1:1",
                   no_proxy="127.0.0.1", NO_PROXY="127.0.0.1")
        command = [executable, "--headless", "--startup", "clock", "--floppy-inserted",
                   "--data-dir", root / "data", "--state-dir", root / "state",
                   "--http-port", str(port), "--run-for-ms", str((seconds + 90) * 1000)]
        process = subprocess.Popen(command, env=env, stdout=subprocess.DEVNULL)
        try:
            def check_alive():
                if process.poll() is not None:
                    raise TargetExited(process.returncode)

            def read():
                check_alive()
                try:
                    data = sample(url, opener)
                    if data["target"] != "desktop":
                        raise RuntimeError("Unexpected diagnostics source")
                    if os.name == "posix":
                        rss = subprocess.check_output(["ps", "-o", "rss=", "-p", str(process.pid)])
                        data["hostRssBytes"] = int(rss) * 1024
                except (OSError, HTTPException, subprocess.CalledProcessError) as error:
                    check_alive()
                    raise OSError("Diagnostics sample failed") from error
                check_alive()
                return data

            deadline = time.monotonic() + 30
            while True:
                try:
                    read()
                    break
                except OSError:
                    if time.monotonic() >= deadline:
                        raise
                    time.sleep(0.2)
            print(f"Simulator PID {process.pid}, diagnostics on port {port}, output {output}", flush=True)
            return profile(output, seconds, interval, read)
        finally:
            if process.poll() is None:
                process.terminate()
                try:
                    process.wait(timeout=10)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--simulator", default=os.environ.get("MACLOCK_SIMULATOR"))
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--seconds", type=int, default=86400)
    parser.add_argument("--interval", type=int, default=60)
    args = parser.parse_args()
    if not args.simulator:
        parser.error("Set MACLOCK_SIMULATOR or pass --simulator")
    result = soak(args.simulator, args.out, args.seconds, args.interval)
    print(json.dumps(result, indent=2))
    if any(result[key] for key in ("failures", "restarts", "interrupted", "missedIntervals")):
        raise SystemExit(1)
