"""Exercise the actual firmware routes with isolated simulator data."""
import json
import os
import unittest
from urllib.parse import urlencode
from urllib.request import urlopen
from urllib.error import HTTPError

import test_configuration_backup as fixtures


@unittest.skipUnless(os.getenv("MACLOCK_SIMULATOR"), "set MACLOCK_SIMULATOR")
class CompanionTests(unittest.TestCase):
    def setUp(self):
        self.device = fixtures.BackupTests()
        self.addCleanup(self.device.doCleanups)
        self.device.setUp()

    def api(self, section, payload=None, status=200):
        endpoint = self.device.base.split("configuration/")[0] + "plus/" + section
        data = None if payload is None else urlencode({"json": json.dumps(payload)}).encode()
        try:
            response = urlopen(endpoint, data, timeout=6)
        except HTTPError as exc:
            response = exc
        with response:
            self.assertEqual(response.status, status)
            return json.load(response)

    def test_floppy_rules(self):
        self.assertEqual(self.api("floppy")["insert"], "none")
        rules = dict(insert="timer", remove="sound", minutes=14)
        self.api("floppy", rules)
        self.api("floppy", dict(rules, minutes=0), 400)
        self.api("floppy", dict(rules, remove="bad"), 400)
        self.device.stop()
        self.device.start()
        self.assertEqual(self.api("floppy"), rules)

    def test_navigation(self):
        state = self.api("navigation")
        order = ["timer", "pomodoro", "agenda", "month", "forecast", "history",
                 "world", "countdown", "inbox", "home", "rss", "jukebox",
                 "arcade", "pixel", "terminal", "parody", "diagnostic"]
        available = state.pop("available")
        self.assertIn("timer", available)
        self.assertNotIn("rss", available)
        self.assertEqual(state, dict(order=order, favorites=order, timeout=120, overlay=3, rotary=True))

        # An unavailable favorite retains its position. Client-supplied
        # availability must not override the live device's capabilities.
        plan = dict(order=order[::-1], favorites=["rss", "timer"], timeout=0, overlay=30, rotary=False)
        self.api("navigation", dict(plan, available=["rss"]))
        for change in (dict(order=order[1:]), dict(order=["month"] + order[1:]),
                       dict(order=["bogus"] + order[1:]), dict(favorites=["timer", "timer"]),
                       dict(favorites=["invalid"]), dict(favorites=None), dict(timeout=-1),
                       dict(timeout=3601), dict(overlay=0), dict(overlay=31), dict(rotary=1)):
            self.api("navigation", {**plan, **change}, 400)
        self.device.stop()
        self.device.start()
        saved = self.api("navigation")
        self.assertNotIn("rss", saved.pop("available"))
        self.assertEqual(saved, plan)
        self.api("navigation", dict(plan, favorites=[]))
        self.assertEqual(self.api("navigation")["favorites"], [])

    def test_navigation_migrates_hidden_shortcuts_if_settings_missing_or_invalid(self):
        import struct
        self.device.stop()
        # Legacy page numbers 0 and 4 were RSS and Pomodoro, not Timer or Forecast.
        entries = [(b"maclock-plus/deskTrash", struct.pack("<I", 0x11)),
                   (b"maclock-plus/navigation", b'{"order":["unknown"]}')]
        prefs = b"MLPREF1\0" + struct.pack("<I", len(entries))
        for key, value in entries:
            prefs += struct.pack("<II", len(key), len(value)) + key + value
        (self.device.live.parent / "preferences.bin").write_bytes(prefs)
        self.device.start()
        state = self.api("navigation")
        self.assertEqual(set(state["order"]) - set(state["favorites"]), {"rss", "pomodoro"})
        self.assertIn("timer", state["favorites"])

    def test_face_rotation(self):
        plan = dict(mode="interval", minutes=5, faces=["mine", "macintosh"])
        self.api("rotation", plan)
        for change in (dict(minutes=0), dict(faces=["../a"]), dict(faces=[]), dict(mode="unknown")):
            self.api("rotation", {**plan, **change}, 400)
        self.assertEqual(self.api("rotation"), plan)
        self.device.stop()
        self.device.start()
        self.assertEqual(self.api("rotation"), plan)
        self.api("rotation", dict(mode="off", minutes=10, faces=[]))

    def test_pomodoro_session(self):
        prefs = {"focus": 25, "rest": 5, "goal": 4}
        self.api("pomodoro", {**prefs, "focus": 0}, 400)
        self.api("pomodoro", prefs)
        self.api("pomodoro/start", {})
        state = self.api("pomodoro")
        self.assertTrue(state["running"])
        self.assertIn(state["remaining"], range(1495, 1501))
        self.api("pomodoro/pause", {})
        self.assertFalse(self.api("pomodoro")["running"])
        self.api("pomodoro/reset", {})
        self.assertEqual(self.api("pomodoro")["completed"], 0)

    def test_weather_history(self):
        data = self.api("history")
        self.assertTrue(data["pressure"])
        self.assertEqual(data["trend"], "learning")
        self.assertNotIn("change", data)
        self.assertFalse(data["fahrenheit"])
        self.assertEqual(len(data["points"]), 1)
        temp, pressure = data["points"][0]
        self.assertTrue(-1000 < temp < 1500)
        self.assertTrue(8000 < pressure < 12000)

    def test_world_offsets(self):
        self.assertEqual(self.api("world"), {"cities": []})
        plan = {"cities": [{"name": "Mumbai", "offset": 270}, {"name": "Seattle", "offset": -540}]}
        self.api("world", plan)
        self.api("world", {"cities": [{"name": "Asia", "offset": 2000}]}, 400)
        self.api("world", {"cities": None}, 400)
        self.assertEqual(self.api("world"), plan)
        self.api("world", {"cities": []})
        self.device.stop()
        self.device.start()
        self.assertEqual(self.api("world"), {"cities": []})
        self.assertNotIn("world", self.api("navigation")["available"])

    def test_countdown_date(self):
        plan = dict(title="Rome", target="2028-02-29T04:05")
        self.api("countdown", plan)
        for bad in ["2027-02-29T10:00", "2080-13-01T10:00", "2028-12-01T24:00", "2030-07-14"]:
            self.api("countdown", dict(plan, target=bad), 400)
        self.assertEqual(self.api("countdown"), plan)
        self.api("countdown", dict(title="", target=""))
        self.assertNotIn("countdown", self.api("navigation")["available"])

    def test_theme_persistence(self):
        for mode in ("classic", "dark", "amber", "green", "paper"):
            self.api("theme", {"mode": mode})
            self.assertEqual(self.api("theme")["mode"], mode)
        self.api("theme", {"mode": "bad"}, 400)
        self.device.stop()
        self.device.start()
        self.assertEqual(self.api("theme")["mode"], "paper")

    def install_jukebox_fixture(self):
        self.device.stop()
        # A silent MPEG-1 Layer III frame, after an ID3v2 tag.
        payload = b"ID3\x04\x00\x00\x00\x00\x00\x02xx\xff\xfb\x90\x64" + bytes(413)
        for path in ["quack.mp3", "downloaded/test.mp3", "jukebox-old/tone.mp3",
                     "jukebox/tone.mp3", "jukebox/album/second.MP3"]:
            target = self.device.live / path
            target.parent.mkdir(exist_ok=True, parents=True)
            target.write_bytes(payload)
        (self.device.live / "jukebox/tag.mp3").write_bytes(b"ID3\x04" + bytes(10))
        self.device.start()

    def test_jukebox_playlist(self):
        self.install_jukebox_fixture()
        plan = {"tracks": ["/jukebox/album/second.MP3", "/jukebox/tone.mp3"], "volume": 40}
        self.api("jukebox", plan)
        for invalid in ["/quack.mp3", "/downloaded/test.mp3", "/jukebox-old/tone.mp3",
                        "/jukebox/../quack.mp3", "/jukebox/tone.mp3\0x", "/jukebox/tag.mp3",
                        "../disk1.dsk", "/jukebox/missing.mp3", "/disk2.dsk"]:
            self.api("jukebox", dict(plan, tracks=[invalid]), 400)
        self.api("jukebox", dict(plan, volume=101), 400)
        self.assertEqual(self.api("jukebox"), plan)

    def test_jukebox_only_offers_readable_tracks(self):
        # The backup fixture's test.mp3 is arbitrary text, not an MPEG stream.
        self.assertNotIn("jukebox", self.api("navigation")["available"])
        self.device.upload_file("sound/upload", "tag.mp3", b"ID3\x04" + bytes(10), 201)
        self.assertNotIn("jukebox", self.api("navigation")["available"])
        # Synthetic ID3v2 tag followed by a silent MPEG-1 Layer III frame.
        payload = b"ID3\x04\x00\x00\x00\x00\x00\x02xx\xff\xfb\x90\x64" + bytes(413)
        sound = self.device.upload_file("sound/upload", "tone.mp3", payload, 201)
        self.api("jukebox", dict(tracks=[sound["path"]], volume=40), 400)
        self.assertNotIn("jukebox", self.api("navigation")["available"])
        self.install_jukebox_fixture()
        self.assertIn("jukebox", self.api("navigation")["available"])
        root = self.device.base.split("configuration/")[0]
        with urlopen(root + "state", timeout=5) as response:
            sounds = json.load(response)["sounds"]
        self.assertIn("/quack.mp3", [item["path"] for item in sounds])
        self.assertEqual([item["path"] for item in sounds if item.get("jukebox")],
                         ["/jukebox/album/second.MP3", "/jukebox/tone.mp3"])
        self.device.stop()
        for path in ["jukebox/tone.mp3", "jukebox/album/second.MP3"]:
            (self.device.live / path).unlink()
        self.device.start()
        self.assertNotIn("jukebox", self.api("navigation")["available"])

    def test_jukebox_filters_legacy_playlist(self):
        import struct
        self.install_jukebox_fixture()
        self.device.stop()
        key = b"maclock-plus/jukebox"
        tracks = ["/quack.mp3", "/jukebox/tone.mp3", "/downloaded/test.mp3"]
        value = json.dumps(dict(tracks=tracks, volume=35)).encode()
        prefs = b"MLPREF1\0" + struct.pack("<III", 1, len(key), len(value)) + key + value
        (self.device.live.parent / "preferences.bin").write_bytes(prefs)
        self.device.start()
        self.assertEqual(self.api("jukebox"), dict(tracks=["/jukebox/tone.mp3"], volume=35))

    def test_live_socket(self):
        import socket
        from urllib.parse import urlsplit
        port = self.api("live")["port"]
        base = urlsplit(self.device.base)
        def connect(origin):
            peer = socket.create_connection(("127.0.0.1", port), timeout=5)
            self.addCleanup(peer.close)
            request = (f"GET /live HTTP/1.1\r\nHost: 127.0.0.1:{port}\r\n"
                       f"Origin: {origin}\r\nConnection: Upgrade\r\nUpgrade: websocket\r\n"
                       "Sec-WebSocket-Version: 13\r\nSec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n\r\n")
            peer.sendall(request.encode())
            stream = peer.makefile("rb")
            self.addCleanup(stream.close)
            return peer, stream
        peer, stream = connect("http://untrusted.invalid")
        self.assertNotIn(b"101", stream.readline())
        peer, stream = connect("http://" + base.netloc)
        self.assertIn(b"101 Switching", stream.readline())
        headers = b""
        for line in stream:
            if line == b"\r\n": break
            headers += line
        self.assertIn(b"s3pPLMBiTxaQ9kYGzzhZRbK+xOo=", headers)
        def read():
            opcode, size = stream.read(2)
            if size == 126:
                size = int.from_bytes(stream.read(2), "big")
            return opcode, stream.read(size)
        opcode, payload = read()
        self.assertEqual(opcode, 129)
        self.assertIn("uptime", json.loads(payload))
        peer.sendall(bytes([137, 129, 1, 2, 3, 4, ord("a") ^ 1]))
        self.assertEqual(read(), (138, b"a"))

    def test_clock_shortcuts_start_timer_without_a_widget(self):
        import time
        from urllib.request import Request
        root = self.device.base.split("configuration/")[0]
        for _ in range(25):
            with urlopen(root + "plus/mirror", timeout=5) as response:
                if response.status == 200:
                    break
            time.sleep(.1)
        else:
            self.fail("no frame")
        # Two favorites, one unavailable: right arrow must skip Home.
        config = self.api("navigation")
        self.api("navigation", dict(config, favorites=["home", "timer"]))
        for x, y in [(150, 210), (250, 200), (150, 160)]:
            req = Request(root + "plus/tap", urlencode(dict(x=x, y=y)).encode(),
                          {"X-Maclock-Remote": "1"})
            with urlopen(req, timeout=5) as response:
                self.assertEqual(response.status, 200)
            time.sleep(.25)
        with urlopen(root + "state", timeout=5) as response:
            timers = json.load(response)["timers"]
        self.assertGreater(timers[0]["remaining"], 0)
        self.assertEqual(timers[1]["remaining"], 0)
        req = Request(root + "plus/tap", b"x=150&y=160", {"X-Maclock-Remote": "1"})
        with urlopen(req, timeout=5) as response:
            self.assertEqual(response.status, 200)
        time.sleep(.25)
        with urlopen(root + "state", timeout=5) as response:
            self.assertTrue(json.load(response)["timers"][0]["paused"])

    def test_mirror_controls(self):
        import time
        from urllib.request import Request
        root = self.device.base.split("configuration/")[0]

        def control(command, status=200, header=True):
            headers = {"X-Maclock-Remote": "1"} if header else {}
            req = Request(root + "plus/control", urlencode(dict(command=command)).encode(), headers)
            try:
                response = urlopen(req, timeout=5)
            except HTTPError as exc:
                response = exc
            with response:
                self.assertEqual(response.status, status, command)

        def frame():
            for _ in range(25):
                with urlopen(root + "plus/mirror", timeout=5) as response:
                    if response.status == 200:
                        return response.read()
                time.sleep(.1)
            self.fail("no frame")

        def state():
            with urlopen(root + "state", timeout=5) as response:
                return json.load(response)

        control("clock", 409)
        frame()
        control("clock", 403, header=False)
        control("reset", 400)
        level = state()["appearance"]["brightness"]
        direction = -1 if level else 1
        control("left" if direction < 0 else "right")
        self.assertEqual(state()["appearance"]["brightness"], level + direction)
        control("right" if direction < 0 else "left")
        self.assertEqual(state()["appearance"]["brightness"], level)
        with urlopen(root + "screensaver", b"action=launch&mode=2&delay=1", timeout=5) as response:
            self.assertTrue(json.load(response)["ok"])
        self.assertTrue(state()["screensaver"]["active"])
        frame()
        control("touch")
        self.assertFalse(state()["screensaver"]["active"])
        time.sleep(.2)
        clock = frame()[:304*20*2]
        # Inside an app the wheel browses pages, without adjusting brightness.
        for point in (b"x=284&y=200", b"x=150&y=200"):
            req = Request(root + "plus/tap", point, {"X-Maclock-Remote": "1"})
            with urlopen(req, timeout=5) as response:
                self.assertEqual(response.status, 200)
            time.sleep(.25)
        timer = frame()[304*26*2:304*45*2]
        control("right")
        time.sleep(.25)
        self.assertNotEqual(frame()[304*26*2:304*45*2], timer)
        self.assertEqual(state()["appearance"]["brightness"], level)
        control("clock")
        time.sleep(.25)
        self.assertEqual(frame()[:304*20*2], clock)
        control("clock")
        time.sleep(.25)
        self.assertNotEqual(frame()[:304*20*2], clock)
        control("clock", 409)  # Calibration still requires a physical press.
        self.device.stop()
        self.device.start({"MACLOCK_TEST_LOCK_PANEL": "1"})
        root = self.device.base.split("configuration/")[0]
        control("alarm", 403)

    def test_mirror_access(self):
        import time
        from urllib.request import Request
        root = self.device.base.split("configuration/")[0] + "plus/"
        for _ in range(25):
            with urlopen(root + "mirror", timeout=5) as response:
                if response.status == 200:
                    self.assertEqual(len(response.read()), 304 * 224 * 2)
                    self.assertEqual(response.headers["Cache-Control"], "no-store")
                    break
            time.sleep(.1)
        else:
            self.fail("no frame")
        with self.assertRaises(HTTPError) as error:
            urlopen(root + "tap", b"x=1&y=1", timeout=5)
        self.assertEqual(error.exception.code, 403)
        for x, y, status in [(304, 0, 400), (-1, 0, 400), (0, 224, 400), (303, 223, 200)]:
            req = Request(root + "tap", urlencode(dict(x=x, y=y)).encode(), {"X-Maclock-Remote": "1"})
            try:
                result = urlopen(req, timeout=5)
            except HTTPError as exc:
                result = exc
            with result:
                self.assertEqual(result.status, status)
        self.device.stop()
        self.device.start({"MACLOCK_TEST_LOCK_PANEL": "1"})
        with self.assertRaises(HTTPError) as error:
            urlopen(self.device.base.split("configuration/")[0] + "plus/mirror", timeout=5)
        self.assertEqual(error.exception.code, 403)
