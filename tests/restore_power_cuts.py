"""Opt-in restore interruption matrix. Every process uses an isolated fixture."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from http.client import RemoteDisconnected
import json
import os
import re
import tempfile

import test_configuration_backup as fixtures


def replacement(before):
    config = json.loads(before["configuration.json"])
    settings = config["settings"]
    settings.update(brightness=2, showSeconds=True, continuousSeconds=True, hourFormat=1,
                    language=1, temperatureUnit=1, dateFormat=1, customClockFace="mine",
                    loadingScreen="custom", screensaverMode=2, screensaverDelay=2)
    settings["night"].update(enabled=True, start=21, end=6)
    settings["timer"].update(minutes=37, sound="/downloaded/test.mp3")
    settings["systemSounds"].update(startupVolume=40, floppyVolume=80)
    settings["chime"].update(volume=3, quiet=False)
    for i, alarm in enumerate(config["alarms"]):
        alarm.update(label=f"Updated {i}", hour=12 + i, sound="/downloaded/test.mp3")
    config["touchCalibration"] = dict(minX=10, maxX=290, minY=3, maxY=210)
    config["mqtt"].update(host="local.invalid", username="fixture", doNotDisturb=True)
    config["wifi"].update(city="Berlin", country="DE", timezone="Europe/Berlin")
    return {"configuration.json": json.dumps(config).encode(),
            "floppies/disk2.dsk": b"changed", "floppies/disk3.dsk": b"new",
            "downloaded/test.mp3": b"changed", "clockface/mine/new.png": b"new"}


def trial(rollback, cut, expected_trace=None):
    device = fixtures.BackupTests("test_round_trip")
    faults = {"MACLOCK_TEST_RESTORE_CUT": str(cut)}
    if rollback:
        faults["MACLOCK_TEST_FAIL_RESTORE_KEY"] = "wifi_country"
    try:
        with tempfile.TemporaryFile() as log:
            device.setUp(faults=faults, stderr=log)
            (device.live.parent / "restore-cut-test").touch()
            before = device.archive
            changes = replacement(before)
            personal = device.live / "unrelated.bin"
            personal.write_bytes(b"keep")
            if cut:
                with device.assertRaises((RemoteDisconnected, ConnectionResetError, BrokenPipeError)):
                    device.restore(changes)
                device.assertEqual(device.process.wait(timeout=5), 86, f"cut {cut}")
            else:
                device.restore(changes, 500 if rollback else 200)
                device.stop()
            log.seek(0)
            trace = re.findall(r"^RESTORE_STEP (.+)$", log.read().decode(errors="replace"), re.M)
        if not cut:
            device.assertEqual(trace[:2], ["before", "publish"])
            device.assertIn("eeprom", trace)
            device.assertIn("nvs", trace)
            device.assertGreaterEqual(trace.count("move"), 6)
            device.assertIn("remove-journal", trace)
            device.assertEqual(trace[-1], "cleanup")
        else:
            device.assertEqual(trace, expected_trace[:cut])
        committed = not rollback and "remove-journal" in trace
        expected = {**before, **changes} if committed else before
        for boot in (1, 2):
            device.start()
            actual = device.archive
            device.assertEqual(set(actual), set(expected))
            for path, data in expected.items():
                if path == "configuration.json":
                    device.assertEqual(json.loads(actual[path]), json.loads(data))
                else:
                    device.assertEqual(actual[path], data, path)
            device.assertEqual(personal.read_bytes(), b"keep")
            device.assertFalse((device.live / ".maclock-restore").exists())
            device.stop()
        return trace
    except Exception as error:
        raise AssertionError(f"rollback={rollback}, cut={cut}: {error}") from error
    finally:
        device.doCleanups()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--trace-only", action="store_true")
    args = parser.parse_args()
    if not os.getenv("MACLOCK_SIMULATOR"):
        parser.error("set MACLOCK_SIMULATOR to the simulator executable")
    for rollback in (False, True):
        trace = trial(rollback, 0)
        print(f"{'Rollback' if rollback else 'Commit'}: {len(trace)} boundaries "
              f"({trace.count('nvs')} NVS, {trace.count('eeprom')} EEPROM)", flush=True)
        if not args.trace_only:
            with ThreadPoolExecutor(max_workers=args.jobs) as pool:
                for _ in pool.map(lambda cut: trial(rollback, cut, trace), range(1, len(trace) + 1)):
                    pass
            print(f"{len(trace)} process interruptions passed, two restarts each", flush=True)


if __name__ == "__main__":
    main()
