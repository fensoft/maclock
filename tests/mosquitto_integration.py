"""Opt-in loopback integration with the example broker, never a user's broker."""
from collections import defaultdict
import json
import os
from pathlib import Path
from queue import Queue
import subprocess
import threading
import time
import unittest
from urllib.parse import urlencode
from urllib.request import urlopen

import paho.mqtt.client as mqtt
import yaml

import test_configuration_backup as fixtures

EXAMPLE = Path(__file__).resolve().parents[1] / "example/homeassistant"
HOST = "127.0.0.1"


def docker(*args):
    return subprocess.check_output(["docker", *args], text=True, timeout=30).strip()


class BrokerIntegration(unittest.TestCase):
    def setUp(self):
        if not os.getenv("MACLOCK_SIMULATOR"):
            self.fail("Set MACLOCK_SIMULATOR to the desktop executable")
        service = yaml.safe_load((EXAMPLE / "docker-compose.yml").read_text())["services"]["mqtt"]
        self.assertEqual(service["image"], "eclipse-mosquitto:2")
        self.assertIn("./mosquitto.conf:/mosquitto/config/mosquitto.conf:ro", service["volumes"])
        # Do not start the demo stack or bind its public ports.
        cid = docker("run", "--rm", "--detach", "--pull=never",
                     "--publish", HOST + "::1883", "--mount",
                     f"type=bind,src={EXAMPLE / 'mosquitto.conf'},dst=/tmp/example.conf,readonly",
                     "--entrypoint", "/usr/sbin/mosquitto", service["image"], "-c", "/tmp/example.conf")
        self.addCleanup(docker, "stop", "-t", "2", cid)
        address, port = docker("port", cid, "1883/tcp").rsplit(":", 1)
        self.assertEqual(address, HOST)
        self.port = int(port)
        self.device = fixtures.BackupTests("test_round_trip")
        self.addCleanup(self.device.doCleanups)
        self.device.setUp()
        self.client, self.messages = self.observe()

    @property
    def api(self):
        return self.device.base.split("configuration/")[0]

    def observe(self):
        client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
        messages = defaultdict(Queue)
        ready = threading.Event()
        client.on_connect = lambda c, *_: c.subscribe("#", qos=1)
        client.on_subscribe = lambda *_: ready.set()
        client.on_message = lambda c, _, msg: messages[msg.topic].put(msg)
        client.connect(HOST, self.port)
        client.loop_start()
        self.addCleanup(client.loop_stop)
        self.addCleanup(client.disconnect)
        self.assertTrue(ready.wait(5), "broker did not acknowledge subscription")
        return client, messages

    def configure(self, enabled):
        data = urlencode(dict(enabled=int(enabled), host=HOST, port=self.port, clearPassword=1))
        with urlopen(self.api + "mqtt", data.encode(), timeout=4) as response:
            self.assertTrue(json.load(response)["ok"])

    def status(self, **expected):
        deadline = time.monotonic() + 5
        while True:
            with urlopen(self.api + "status", timeout=4) as response:
                actual = json.load(response)["mqtt"]
            if all(actual[key] == value for key, value in expected.items()):
                return actual
            if time.monotonic() >= deadline:
                self.fail(f"Expected {expected}, got {actual}")
            time.sleep(0.05)

    def publish(self, topic, payload, retained=False):
        result = self.client.publish(topic, payload, qos=1, retain=retained)
        result.wait_for_publish(timeout=4)
        self.assertTrue(result.is_published())

    def test_discovery_reconnect_and_disable(self):
        initial = self.status(connected=False)
        device, base = initial["deviceId"], initial["topicBase"]
        discovery = f"homeassistant/device/{device}/config"
        availability = base + "/availability"
        command = base + "/notification/set"
        # Deliberately replay only a harmless fixture notification.
        self.publish(command, '{"id":"replay","message":"fixture"}', retained=True)
        self.configure(True)
        self.status(connected=True, currentId="replay")
        self.assertEqual(self.messages[availability].get(timeout=5).payload, b"online")
        config = json.loads(self.messages[discovery].get(timeout=5).payload)
        self.assertEqual(config["dev"]["ids"], device)
        self.assertEqual(config["avty_t"], availability)
        self.assertEqual((config["pl_avail"], config["pl_not_avail"]), ("online", "offline"))
        components = config["cmps"]
        self.assertEqual(set(components), set("""
            status beacon notification sound sound_volume backlight stop_sound
            dismiss_notification do_not_disturb timer_start timer_cancel screensaver
            screensaver_launch reboot wifi_rssi firmware_version temperature mqtt_error
        """.split()))
        for key, entity in components.items():
            self.assertEqual(entity["unique_id"], device + "_" + key)
            if "stat_t" in entity:
                self.assertEqual(entity["stat_t"], base + "/status")
            if "cmd_t" in entity:
                self.assertTrue(entity["cmd_t"].startswith(base + "/"))
                self.assertFalse(entity.get("retain", False))
        self.assertEqual(components["notification"]["cmd_t"], command)
        _, retained = self.observe()
        for topic in (availability, discovery, base + "/status"):
            self.assertTrue(retained[topic].get(timeout=5).retain, topic)
        self.publish(base + "/notification/dismiss", "1")
        self.status(lastId="replay", currentId="", lastResult="dismissed")
        self.configure(True)  # close the session and resubscribe to the same broker
        for expected in (b"offline", b"online"):
            self.assertEqual(self.messages[availability].get(timeout=5).payload, expected)
        self.assertEqual(json.loads(self.messages[discovery].get(timeout=5).payload), config)
        self.publish(command, '{"id":"after","message":"new"}')
        self.status(currentId="after", pendingId="")
        self.publish("homeassistant/status", "online")
        self.assertEqual(json.loads(self.messages[discovery].get(timeout=5).payload), config)
        self.device.stop()  # ungraceful exit exercises the broker's last will
        self.assertEqual(self.messages[availability].get(timeout=5).payload, b"offline")
        self.device.start()
        self.status(connected=True, currentId="replay")  # no ID history across a reboot
        self.assertEqual(self.messages[availability].get(timeout=5).payload, b"online")
        self.assertEqual(json.loads(self.messages[discovery].get(timeout=5).payload), config)
        self.publish(command, '{"id":"pending","message":"still queued"}')
        self.status(currentId="replay", pendingId="pending")
        self.configure(False)
        self.assertEqual(self.messages[discovery].get(timeout=5).payload, b"")
        self.assertEqual(self.messages[availability].get(timeout=5).payload, b"offline")
        self.status(connected=False, status="Disabled", displayState="idle",
                    currentId="", pendingId="")
        # A fresh subscriber gets only the offline marker, not the last
        # message contents or obsolete discovery configuration.
        _, final = self.observe()
        self.assertEqual(final[availability].get(timeout=5).payload, b"offline")
        self.publish("fixture/barrier", "done")
        final["fixture/barrier"].get(timeout=5)
        self.assertTrue(final[discovery].empty() and final[base + "/status"].empty())
        self.assertEqual(self.device.export()["floppies/disk2.dsk"], b"original")


if __name__ == "__main__":
    unittest.main()
