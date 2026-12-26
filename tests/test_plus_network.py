"""Isolated MQTT and network integrations; never use a real broker or profile."""
import json
import os
import socket
import time
import unittest
from urllib.parse import urlencode
from urllib.request import urlopen
from urllib.error import HTTPError

import test_configuration_backup as fixtures


@unittest.skipUnless(os.getenv("MACLOCK_SIMULATOR"), "set MACLOCK_SIMULATOR")
class NetworkTests(unittest.TestCase):
    def setUp(self):
        self.device = fixtures.BackupTests()
        self.addCleanup(self.device.doCleanups)
        self.device.setUp()

    def api(self, path, payload=None, status=200):
        endpoint = self.device.base.split("configuration/")[0] + "plus/" + path
        data = None if payload is None else urlencode({"json": json.dumps(payload)}).encode()
        try:
            response = urlopen(endpoint, data, timeout=5)
        except HTTPError as exc:
            response = exc
        with response:
            self.assertEqual(response.status, status)
            return json.load(response)

    def connect(self):
        with socket.socket() as broker:
            broker.bind(("127.0.0.1", 0))
            broker.listen()
            broker.settimeout(4)
            config = dict(enabled=1, host="127.0.0.1", port=broker.getsockname()[1], clearPassword=1)
            endpoint = self.device.base.split("configuration/")[0] + "mqtt"
            with urlopen(endpoint, urlencode(config).encode(), timeout=3) as response:
                self.assertTrue(json.load(response)["ok"])
            self.client = broker.accept()[0]
            self.addCleanup(self.client.close)
            self.client.settimeout(3)
            self.assertEqual(self.client.recv(1024)[0], 0x10)
            self.client.sendall(bytes.fromhex("20020000"))
            return self.receive_until(b"homeassistant/device/")

    def receive_until(self, expected):
        received = bytearray()
        while expected not in received:
            packet = self.client.recv(16384)
            self.assertTrue(packet)
            received.extend(packet)
        return received

    def publish(self, topic, payload):
        name = topic.encode()
        body = len(name).to_bytes(2, "big") + name + payload
        self.assertLess(len(body), 128)
        self.client.sendall(bytes((0x30, len(body))) + body)

    def wait(self, path, key, expected):
        for _ in range(50):
            actual = self.api(path)
            if actual[key] == expected:
                return actual
            time.sleep(0.05)
        self.fail(f"Expected {key}={expected}, received {actual}")

    def test_face_slots(self):
        slots = ["house/outside"] + [""] * 5
        self.api("variables", dict(topics=slots))
        for bad in ["#", "house/+", "a\n", "a" * 80, 1, "maclock/simulator/reboot"]:
            self.api("variables", dict(topics=[bad] + slots[1:]), 400)
        self.device.stop()
        self.device.start()
        self.assertEqual(self.api("variables")["topics"], slots)
        self.assertIn(b"house/outside", self.connect())
        self.publish(slots[0], b"19.5")
        self.wait("variables", "values", ["19.5"] + ["--"] * 5)
        self.publish(slots[0], b"A" * 49)
        self.wait("variables", "values", ["--"] * 6)

    def test_locked_variables(self):
        self.device.stop()
        self.device.start({"MACLOCK_TEST_LOCK_PANEL": "1"})
        self.api("variables", status=403)
        self.api("variables", dict(topics=[""] * 6), 403)

    def test_notification_history(self):
        self.connect()
        self.assertNotIn("inbox", self.api("navigation")["available"])
        topic = "maclock/simulator/notification/set"
        self.publish(topic, b'{"id":"a","message":"First"}')
        self.publish(topic, b'{"id":"a","message":"Duplicate"}')
        self.publish(topic, b'{"id":"b","message":"Second","priority":"high"}')
        rows = self.wait("notifications", "unread", 2)["items"]
        self.assertEqual([row["message"] for row in rows], ["Second", "First"])
        self.assertTrue(rows[0]["high"])
        self.api("notifications/read", {"serial": rows[0]["serial"]})
        self.assertEqual(self.api("notifications")["unread"], 1)
        self.api("notifications/read", {"serial": 9999}, 400)
        self.publish("maclock/simulator/notification/dismiss", b"1")
        self.wait("notifications", "unread", 0)
        self.assertIn("inbox", self.api("navigation")["available"])

    def test_dashboard_commands(self):
        slots = ["home/kitchen/state"] + [""] * 5
        self.api("variables", dict(topics=slots))
        light = dict(name="Kitchen", slot=1, command="home/kitchen/set")
        sensor = dict(name="Monitor", slot=1, command="")
        self.api("dashboard", dict(tiles=[light, sensor]))
        for changes in (dict(slot=0), dict(name=""), dict(command="a/+"), dict(command="maclock/x")):
            self.api("dashboard", dict(tiles=[{**light, **changes}]), 400)
        self.api("dashboard", dict(tiles=[light] * 5), 400)
        self.api("dashboard/switch", dict(**light, on=True), 400)
        self.connect()
        self.assertNotIn("home", self.api("navigation")["available"])
        self.publish(slots[0], b"OFF")
        self.wait("dashboard", "values", ["OFF"] + ["--"] * 5)
        self.assertIn("home", self.api("navigation")["available"])
        self.api("dashboard/switch", dict(**sensor, on=True), 400)
        self.api("dashboard/switch", dict(**light, on=1), 400)
        self.api("dashboard/switch", dict(**light, on=True, extra="ignored"), 400)
        self.api("dashboard/switch", dict(**light, on=True))
        self.receive_until(b"home/kitchen/setON")
        self.client.close()
        self.wait("dashboard", "online", False)
        self.assertNotIn("home", self.api("navigation")["available"])

    def serve(self, body=b""):
        from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
        from threading import Thread

        received = []

        class Handler(BaseHTTPRequestHandler):
            def log_message(self, *args):
                pass

            def do_POST(self):
                received.append((self.path, json.loads(self.rfile.read(int(self.headers["Content-Length"])))))
                self.send_response(204)
                self.end_headers()

            def do_GET(self):
                received.append(self.path)
                self.send_response(200)
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)

        server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        self.addCleanup(server.server_close)
        self.addCleanup(server.shutdown)
        Thread(target=server.serve_forever, daemon=True).start()
        return f"http://127.0.0.1:{server.server_port}/private-key", received

    def test_write_only_hooks(self):
        url, received = self.serve()
        self.api("webhooks", dict(insert=url, remove=""))
        self.device.stop()
        self.device.start()
        self.assertNotIn("private-key", json.dumps(self.api("webhooks")))
        self.assertEqual(received, [])
        self.api("webhooks/insert", {})
        self.wait("webhooks", "insertStatus", 204)
        self.assertEqual(received, [("/private-key", {"event": "insert"})])
        self.api("webhooks/remove", {}, 400)
        self.api("webhooks", dict(insert="", remove="", clearInsert=True))
        self.assertFalse(self.api("webhooks")["insertSet"])
        self.api("webhooks/insert", {}, 400)
        self.api("webhooks", dict(insert="ftp://invalid", remove=""), 400)

    def test_calendar_fetch(self):
        feed = (b"BEGIN:VCALENDAR\r\nBEGIN:VEVENT\r\nDTSTART:20990821T080000Z\r\n"
                b"SUMMARY:Team\\, sync\r\nEND:VEVENT\r\nEND:VCALENDAR\r\n")
        url, received = self.serve(feed)
        self.api("calendar", dict(url=url, offset=120))
        result = self.wait("calendar", "status", 200)
        self.assertNotIn("private-key", json.dumps(result))
        self.assertEqual(result["items"], [dict(title="Team, sync", detail="2099-08-21 10:00")])
        self.assertIn("agenda", self.api("navigation")["available"])
        self.assertEqual(received, ["/private-key"])
        self.api("calendar", dict(url="", offset=900), 400)
        self.api("calendar", dict(url="", offset=0, clear=True))
        self.assertFalse(self.api("calendar")["configured"])
        self.assertFalse(self.api("calendar")["items"])
        self.assertNotIn("agenda", self.api("navigation")["available"])
        self.assertIn("month", self.api("navigation")["available"])

    def test_rss_and_atom(self):
        rss = b"<rss><channel><title>Channel</title><item><title>A &amp; B</title></item></channel></rss>"
        atom = b"<feed><entry><title><![CDATA[Update]]></title><updated>2026-03-01</updated></entry></feed>"
        for name, body, title in (("rss", rss, "A & B"), ("rss2", atom, "Update")):
            url, hits = self.serve(body)
            self.api(name, dict(url=url))
            state = self.wait(name, "status", 200)
            self.assertNotIn("private-key", json.dumps(state))
            self.assertEqual([row["title"] for row in state["items"]], [title])
            self.assertEqual(hits, ["/private-key"])
        self.assertEqual(self.api("rss")["items"][0]["title"], "A & B")
        url, _ = self.serve(b"x" * 50000)
        self.api("rss", dict(url=url))
        self.assertFalse(self.wait("rss", "status", -1)["items"])
        self.assertIn("rss", self.api("navigation")["available"])  # Only the second feed remains.
        self.api("rss2", dict(url="", clear=True))
        self.assertNotIn("rss", self.api("navigation")["available"])
