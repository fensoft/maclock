"""Run with MACLOCK_SIMULATOR pointing at the built desktop executable."""
import io
import json
import os
from pathlib import Path
import shutil
import socket
import subprocess
import tempfile
import time
import unittest
from urllib.error import HTTPError, URLError
from urllib.parse import urlencode
from urllib.request import Request, urlopen
import zipfile


@unittest.skipUnless(os.getenv("MACLOCK_SIMULATOR"), "set MACLOCK_SIMULATOR")
class BackupTests(unittest.TestCase):
    def setUp(self, *, faults=None, stderr=None):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.data = self.root / "data"
        self.live = self.root / "state" / "littlefs"
        self.live.mkdir(parents=True)
        self.data.mkdir()
        builtins = Path(__file__).resolve().parents[1] / "data"
        for path in builtins.glob("*.png"):
            shutil.copyfile(path, self.data / path.name)
        for group in ("clockface", "loading"):
            shutil.copytree(builtins / group / "macintosh", self.data / group / "macintosh")
        # Prevent any emulator media provisioning. Never mount a personal profile.
        for path in ["disk1.dsk", "vMac.ROM"]:
            (self.data / path).write_bytes(b"synthetic")
        for path in ["clockface/mine/clockface.json", "clockface/mine/image.png",
                     "screensaver/photo.jpg", "loading/custom/loading.json",
                     "downloaded/test.mp3", "disk2.dsk"]:
            target = self.live / path
            target.parent.mkdir(parents=True, exist_ok=True)
            if path.endswith(".json"):
                kind = "clock-face" if path.startswith("clockface/") else "loading-screen"
                target.write_text(json.dumps(dict(format="maclock-" + kind, version=1,
                                                  width=304, height=224, objects=[])))
            else:
                target.write_bytes(b"original")
        self.start(faults, stderr=stderr)

    def start(self, faults=None, *, stderr=None):
        with socket.socket() as sock:
            sock.bind(("127.0.0.1", 0))
            port = sock.getsockname()[1]
        self.base = f"http://127.0.0.1:{port}/api/configuration/"
        self.process = subprocess.Popen([
            os.environ["MACLOCK_SIMULATOR"], "--headless", "--startup", "clock", "--floppy-inserted",
            "--data-dir", str(self.data), "--state-dir", str(self.live.parent),
            "--http-port", str(port), "--run-for-ms", "60000",
        ], stdout=subprocess.DEVNULL, stderr=stderr, env=dict(os.environ, http_proxy="http://127.0.0.1:1",
            https_proxy="http://127.0.0.1:1", no_proxy="127.0.0.1", **(faults or {})))
        self.addCleanup(self.stop)
        for _ in range(150):
            try:
                if faults and faults.get("MACLOCK_TEST_PROVISIONING"):
                    with urlopen(self.base.split("configuration/")[0] + "minivmac/files", timeout=5) as response:
                        self.assertTrue(json.load(response)["provisioning"])
                elif faults and faults.get("MACLOCK_TEST_LOCK_PANEL"):
                    with urlopen(self.base.split("configuration/")[0] + "state", timeout=5) as response:
                        self.assertFalse(json.load(response)["maintenanceAllowed"])
                else:
                    self.archive = self.export()
                return
            except URLError:
                if self.process.poll() is not None:
                    break
                time.sleep(0.1)
        self.fail(f"Simulator did not start: {self.process.poll()}")

    def stop(self):
        if self.process.poll() is None:
            self.process.terminate()
            self.process.wait(timeout=10)

    def export(self):
        with urlopen(self.base + "export", timeout=5) as response:
            with zipfile.ZipFile(io.BytesIO(response.read())) as archive:
                return {name: archive.read(name) for name in archive.namelist()}

    def restore(self, entries, status=200, query="", preview=False):
        body = io.BytesIO()
        body.write(b'--boundary\r\nContent-Disposition: form-data; name="file"; '
                   b'filename="backup.zip"\r\nContent-Type: application/zip\r\n\r\n')
        payload = io.BytesIO()
        with zipfile.ZipFile(payload, "w") as archive:
            for name, value in entries.items():
                archive.writestr(name, value)
        body.write(payload.getvalue())
        body.write(b'\r\n--boundary--\r\n')
        request = Request(self.base + ("preview" if preview else "import") + query, body.getvalue(),
                          {"Content-Type": "multipart/form-data; boundary=boundary"})
        try:
            response = urlopen(request, timeout=10)
        except HTTPError as exc:
            response = exc
        with response:
            result = json.load(response)
            self.assertEqual(response.status, status, result)
            return result

    def test_restore_warns_about_missing_selected_projects(self):
        config = json.loads(self.archive["configuration.json"])
        settings = config["settings"]
        settings.update(customClockFace="mine", loadingScreen="custom")
        self.assertEqual(self.restore({"configuration.json": json.dumps(config)},
                                      preview=True).get("missingProjects"), [])
        settings.update(customClockFace="new-face", loadingScreen="new-boot")
        incoming = {"configuration.json": json.dumps(config),
                    "clockface/new-face/clockface.json": self.archive["clockface/mine/clockface.json"],
                    "loading/new-boot/loading.json": self.archive["loading/custom/loading.json"]}
        face, boot = "clockface/new-face", "loading/new-boot"
        for mask, expected in ((127, []), (1, [face, boot]),
                               (5, [boot]), (9, [face]), (4, [])):
            with self.subTest(mask=mask):
                result = self.restore(incoming, query=f"?parts={mask}", preview=True)
                self.assertEqual(result["missingProjects"], expected)
        self.assertEqual(self.export(), self.archive)
        # A retained project can be repaired by an incoming asset alone.
        manifest = self.live / "clockface/new-face/clockface.json"
        manifest.parent.mkdir()
        original = json.loads(incoming["clockface/new-face/clockface.json"])
        original["objects"] = [dict(type="image", template="new.png", x=1, y=1, width=8, height=8)]
        manifest.write_text(json.dumps(original))
        repair = {"configuration.json": incoming["configuration.json"],
                  "clockface/new-face/new.png": b"synthetic"}
        self.assertEqual(self.restore(repair, preview=True)["missingProjects"], [boot])
        result = self.restore(incoming, query="?parts=1")
        for name in ("new-face", "new-boot"):
            self.assertTrue(any(name in warning for warning in result["warnings"]))
        self.assertEqual(json.loads(manifest.read_text()), original)
        self.assertFalse((self.live / "loading/new-boot").exists())

    def test_builtin_projects_pass_simulator_save_validation(self):
        # Only the temporary overlay is writable; no user projects or media.
        self.stop()
        root = Path(__file__).resolve().parents[1] / "data"
        projects = []
        for kind in ("clockface", "loading"):
            for path in sorted((root / kind).glob(f"*/{kind}.json")):
                project = path.parent.name
                if project.startswith("."):
                    continue
                target = self.data / kind / project
                target.mkdir(parents=True, exist_ok=True)
                for image in path.parent.glob("*.png"):
                    if not image.name.startswith("."):
                        shutil.copyfile(image, target / image.name)
                shutil.copyfile(path, target / path.name)
                projects.append((kind, project, path.read_bytes()))
        self.assertGreaterEqual(len(projects), 15)
        self.start()
        for kind, name, data in projects:
            with self.subTest(kind=kind, name=name):
                url = self.base.split("configuration/")[0] + kind + "/project"
                with urlopen(url, urlencode(dict(name=name, json=data)).encode(), timeout=4) as response:
                    self.assertTrue(json.load(response)["ok"])
                with urlopen(url + "?" + urlencode(dict(name=name)), timeout=4) as response:
                    self.assertEqual(json.load(response), json.loads(data))

    def test_sprite_dimensions_checked_before_save_and_selection(self):
        root = self.live / "clockface/mine"
        manifest = root / "clockface.json"
        atlas = root / "image.png"
        # This built-in icon is 32 × 32: a 2 × 2 sheet of 16 × 16 cells.
        shutil.copyfile(self.data / "loading/macintosh/plugin_0x18.png", atlas)
        project = json.loads(manifest.read_bytes())
        layer = dict(id="animation", type="image", template="image.png", x=8, y=8,
                     width=16, height=16, sprite=dict(columns=2, delays_ms=[100, 200, 300]))
        project["objects"] = [layer]
        api = self.base.split("configuration/")[0] + "clockface/"

        def save():
            body = urlencode(dict(name="mine", json=json.dumps(project))).encode()
            return urlopen(api + "project", body, timeout=5)

        with save() as response:
            self.assertTrue(json.load(response)["ok"])
        original = manifest.read_bytes()
        layer["width"] = 17
        with self.assertRaises(HTTPError) as rejected:
            save().close()
        self.assertEqual(rejected.exception.code, 409)
        self.assertEqual(manifest.read_bytes(), original)
        shutil.copyfile(self.data / "loading/macintosh/boot.png", atlas)
        with self.assertRaises(HTTPError) as rejected:
            urlopen(api + "select", b"name=mine", timeout=5).close()
        self.assertEqual(rejected.exception.code, 404)

    def test_urlencoded_project_payload_boundary(self):
        for kind, name in (("loading", "custom"), ("clockface", "mine")):
            path = f"{kind}/{name}/{kind}.json"
            endpoint = self.base.split("configuration/")[0] + kind + "/project"
            # Every tab expands to three bytes in application/x-www-form-urlencoded.
            valid = self.archive[path].ljust(32768, b"\t")
            body = urlencode(dict(name=name, json=valid, create=0)).encode()
            self.assertGreater(len(body), 97000)
            with urlopen(endpoint, body, timeout=5) as response:
                self.assertTrue(json.load(response)["ok"])
            with self.assertRaises(HTTPError) as response:
                urlopen(endpoint, urlencode(dict(name=name, json=valid + b" ")).encode(), timeout=5).close()
            with response.exception as denied:
                self.assertEqual(denied.code, 400)  # firmware validator, not a transport rejection
            self.assertEqual(self.export()[path], valid)

    def test_installed_projects_check_only_the_requested_language(self):
        config = json.loads(self.archive["configuration.json"])
        config["settings"].update(customClockFace="mine", loadingScreen="custom")
        manifests = {}
        for kind, name, size in (("clockface", "mine", 96), ("loading", "custom", 80)):
            path = f"{kind}/{name}/{kind}.json"
            project = json.loads(self.archive[path])
            label = dict(type="text", x=1, y=1, width=280, height=12, template="{tr.hello}")
            if kind == "clockface":
                label.update(template="Default", random=["Hi", "{tr.hello}"])
            project.update(objects=[label], translations={"hello": {"en": "Hi", "fr": "é" * size}})
            manifests[path] = json.dumps(project).encode()
            (self.live / path).write_bytes(manifests[path])

        api = self.base.split("configuration/")[0]
        with urlopen(api + "clockface/select", b"name=mine", timeout=5) as response:
            self.assertTrue(json.load(response)["ok"])
        for language, unavailable in ((0, []), (1, ["clockface/mine", "loading/custom"]), (4, [])):
            config["settings"]["language"] = language
            backup = {"configuration.json": json.dumps(config), **manifests}
            preview = self.restore(backup, query="?parts=1", preview=True)
            self.assertEqual(preview["missingProjects"], unavailable)
        # Replacing a manifest, unlike selecting it, must be safe in every locale.
        config["settings"]["language"] = 0
        for path, content in manifests.items():
            for preview in (True, False):
                self.restore({"configuration.json": json.dumps(config), path: content}, 400, preview=preview)
            self.assertEqual(self.export()[path], content)

    def test_project_translation_limits_before_publication(self):
        for kind, name, maximum in (("clockface", "mine", 191), ("loading", "custom", 159)):
            with self.subTest(kind=kind):
                path = f"{kind}/{name}/{kind}.json"
                base = json.loads(self.archive[path])
                label = dict(type="text", id="welcome", x=1, y=1, width=280, height=12,
                             template="{tr.hello}")
                base.update(objects=[label], translations={"hello": {"en": "Hi", "fr": "é" * (maximum // 2) + "!"}})
                url = self.base.split("configuration/")[0] + kind + "/project"
                def save():
                    return urlopen(url, urlencode(dict(name=name, json=json.dumps(base))).encode(), timeout=4)
                with save() as response:
                    self.assertTrue(json.load(response)["ok"])
                original = self.export()[path]
                base["translations"]["hello"]["fr"] += "!"
                with self.assertRaises(HTTPError) as response:
                    save().close()
                with response.exception as denied:
                    self.assertEqual(denied.code, 400)
                self.assertEqual(self.export()[path], original)

    def test_project_preview_matches_import(self):
        manifest = "clockface/mine/clockface.json"
        project = json.loads(self.archive[manifest])
        icon = dict(type="image", template="image.png", x=1, y=1, width=8, height=8)
        project["objects"] = [icon]
        selected = {"configuration.json": self.archive["configuration.json"]}
        # An existing asset is usable unless the archive replaces it with an empty file.
        valid = {**selected, manifest: json.dumps(project)}
        preview = self.restore(valid, query="?parts=13", preview=True)
        self.assertEqual(preview.get("counts"), [1, None, 1, 0, None, None, None])
        invalid = [{**valid, "clockface/mine/image.png": b""}, {**selected, manifest: b"{}"}]
        icon["template"] = "{weather_asset}.png"
        dynamic = {**selected, manifest: json.dumps(project)}
        for weather in ("sunny", "rainy"):
            dynamic[f"clockface/mine/{weather}.png"] = b"synthetic"
        invalid.append(dynamic)
        for entries in invalid:
            for preview in (True, False):
                self.restore(entries, 400, preview=preview)
                self.assertEqual(self.export(), self.archive)
                self.assertFalse((self.live / ".maclock-restore").exists())
            self.restore(entries, query="?parts=1", preview=True)
        dynamic["clockface/mine/cloudy.png"] = b"synthetic"
        for entries in (dynamic, dict(reversed(list(dynamic.items())))):
            self.restore(entries, preview=True)
        self.assertEqual(self.export(), self.archive)
        self.restore(dynamic, query="?parts=4")
        self.assertEqual(json.loads(self.export()[manifest]), project)

    def test_invalid_project_rejected_before_restore(self):
        for name in ["clockface/mine/clockface.json", "loading/custom/loading.json"]:
            self.restore({**self.archive, name: b"{}"}, 400)
            self.assertEqual(self.export(), self.archive)

    def test_orphan_cleanup_rechecks_manifest_and_exact_revision_names(self):
        endpoint = self.base.split("configuration/")[0] + "project/orphans"
        for kind, name in (("clockface", "mine"), ("loading", "custom")):
            root = self.live / kind / name
            manifest = root / (kind + ".json")
            before = manifest.read_bytes()
            asset = "rev_" + "a" * 24 + "_0.png"
            for filename in (asset, "rev_a.png", "rev_" + "b" * 24 + "_64.png"):
                (root / filename).write_bytes(b"test")
            args = dict(kind=kind, name=name)
            with urlopen(endpoint + "?" + urlencode(args), timeout=5) as res:
                self.assertEqual(json.load(res)["images"], [dict(name=asset, bytes=4)])
            self.assertTrue((root / asset).exists())

            def remove(confirm, expected):
                body = urlencode(dict(args, confirm=confirm, bytes=4)).encode()
                try:
                    response = urlopen(endpoint, body, timeout=5)
                except HTTPError as exc:
                    response = exc
                with response:
                    self.assertEqual(response.status, expected, response.read())

            remove("rev_a.png", 409)
            remove("../" + asset, 409)
            project = json.loads(before)
            project["objects"] = [dict(type="image", template=asset, x=0, y=0, width=8, height=8)]
            manifest.write_text(json.dumps(project))
            remove(asset, 409)
            manifest.write_bytes(b"{}")
            remove(asset, 409)
            self.assertTrue((root / asset).exists())
            manifest.write_bytes(before)
            remove(asset, 200)
            self.assertFalse((root / asset).exists())
            self.assertTrue((root / "rev_a.png").exists())

    def check_revision_failures(self, group, name):
        self.stop()
        root = self.live / group / name
        manifest = root / (group + ".json")
        old = json.loads(manifest.read_text())
        old["objects"] = [
            dict(id=str(i), type="image", template=f"old{i}.png", x=0, y=0, width=8, height=8)
            for i in range(2)
        ]
        manifest.write_text(json.dumps(old))
        images = self.data / "loading/macintosh"
        original = [(images / filename).read_bytes() for filename in ("background.png", "boot.png")]
        for item, pixels in zip(old["objects"], original):
            (root / item["template"]).write_bytes(pixels)

        def assert_current(expected, pixels):
            url = self.base.split("configuration/")[0] + group + "/project?name=" + name
            with urlopen(url, timeout=5) as response:
                actual = json.load(response)
            self.assertEqual(actual, expected)
            self.assertEqual([(root / item["template"]).read_bytes() for item in actual["objects"]],
                             pixels)
            self.assertFalse(list(self.live.glob(".maclock-upload-*")))

        for failure, extension, position in (("first", "png", 1), ("second", "png", 2),
                                              ("json", "json", 1), ("none", "", 0)):
            faults = {"MACLOCK_TEST_FAIL_WRITE": f"/.maclock-upload-0.{extension}",
                      "MACLOCK_TEST_FAIL_WRITE_OPEN": str(position)} if position else {}
            if failure == "none":
                faults.update(MACLOCK_TEST_ABORT_AFTER_END="cancel.png",
                              MACLOCK_TEST_ABORT_UPLOAD="partial.png")
            self.start(faults)
            assert_current(old, original)  # reopened after previous failed publication
            if failure == "none":
                # A stale client must not overwrite an existing revision by name.
                route = f"{group}/asset/upload?name={name}&fresh=1"
                self.upload_file(route, "old0.png", original[1], 400)
                for filename, body in (("bad.gif", original[0]), ("cancel.png", original[0]),
                                       ("partial.png", original[0]), ("huge.png", bytes(1024**2 + 1))):
                    self.upload_file(route, filename, body, 400)
                    self.assertFalse((root / filename).exists())
                assert_current(old, original)
            subprocess.run(["node", str(Path(__file__).with_name("publish_revision.mjs")),
                            self.base.split("/api/")[0], group, name, failure], check=True)
            if position:
                assert_current(old, original)
            self.stop()
        self.start()
        new = json.loads(manifest.read_text())
        self.assertTrue(all(item["template"].startswith("rev_") for item in new["objects"]))
        assert_current(new, original[::-1])

    def test_clockface_revision_write_failures(self):
        self.check_revision_failures("clockface", "mine")

    def test_loading_revision_write_failures(self):
        self.check_revision_failures("loading", "custom")

    def test_saver_studio_validates_persists_launches_and_restores(self):
        def saver(action="save", status=200, **fields):
            request = urlencode(dict(action=action, mode=19, delay=1, **fields)).encode()
            try:
                response = urlopen(self.base.split("configuration/")[0] + "screensaver", request, timeout=5)
            except HTTPError as exc:
                response = exc
            with response:
                self.assertEqual(response.status, status, response.read())

        def state():
            with urlopen(self.base.split("configuration/")[0] + "state", timeout=5) as response:
                return json.load(response)["screensaver"]

        initial = self.archive["configuration.json"]
        scene = state()["scene"]
        scene["layers"].append(dict(kind=1, motion=3, x=100, y=0, size=1, speed=40,
                                    color="#ffff00", text="À demain"))
        saver(scene=json.dumps(scene))
        for invalid in [dict(layers=[]), dict(layers=scene["layers"] * 2),
                        dict(background="#zzzzzz"), dict(layers=[dict(scene["layers"][0], x=101)]),
                        dict(layers=[dict(scene["layers"][0], text="é" * 25)])]:
            saver(status=400, scene=json.dumps({**scene, **invalid}))
        self.stop()
        self.start()
        self.assertEqual(state()["mode"], 19)
        self.assertEqual(state()["scene"], scene)
        self.assertEqual(json.loads(self.archive["configuration.json"])["settings"]["saverScene"], scene)
        saver("launch")
        for _ in range(40):
            if state()["active"]:
                break
            time.sleep(0.05)
        self.assertTrue(state()["active"])
        self.restore({"configuration.json": initial})
        self.stop()
        self.start()
        self.assertEqual(state()["scene"], json.loads(initial)["settings"]["saverScene"])
        self.assertEqual(state()["mode"], 0)

    def test_project_revision_and_selection_survive_restart(self):
        def post(path, status=200, **fields):
            url = self.base.split("configuration/")[0] + path
            try:
                response = urlopen(url, urlencode(fields).encode(), timeout=5)
            except HTTPError as exc:
                response = exc
            with response:
                self.assertEqual(response.status, status, response.read())

        previous = self.archive["loading/custom/loading.json"]
        revision = json.loads(previous)
        revision["objects"] = [dict(id="icon", type="image", template="rev_a.png",
                                    x=0, y=0, width=8, height=8)]
        (self.live / "loading/custom/rev_unpublished.png").write_bytes(b"partial revision")
        post("loading/project", 409, name="custom", json=json.dumps(revision))
        self.assertEqual(self.export()["loading/custom/loading.json"], previous)
        self.stop()
        self.start()
        self.assertEqual(self.archive["loading/custom/loading.json"], previous)
        shutil.copyfile(self.data / "loading/macintosh/boot.png", self.live / "loading/custom/rev_a.png")
        post("loading/project", name="custom", json=json.dumps(revision))
        config = json.loads(self.archive["configuration.json"])
        config["settings"]["loadingScreen"] = "custom"
        self.restore({"configuration.json": json.dumps(config)})
        # Applying Wi-Fi settings reconnects the station; verify persisted selection.
        self.stop()
        self.start()
        post("loading/rename", name="custom", to="renamed")
        self.stop()
        self.start()
        self.assertEqual(json.loads(self.archive["loading/renamed/loading.json"]), revision)
        self.assertEqual(json.loads(self.archive["configuration.json"])["settings"]["loadingScreen"], "renamed")
        post("loading/delete", name="renamed")
        self.assertEqual(json.loads(self.export()["configuration.json"])["settings"]["loadingScreen"], "")

    def test_missing_stock_preferences_survive_asset_refresh(self):
        config = json.loads(self.archive["configuration.json"])
        settings = config["settings"]
        settings["systemSounds"].update(startup="/startup.mp3", floppy="/floppy.mp3")
        settings["chime"]["sound"] = "/quack.mp3"
        settings["timer"]["sound"] = "/startup.mp3"
        for alarm in config["alarms"]:
            alarm["sound"] = "/quack.mp3"
        config["mqtt"]["sound"] = "/floppy.mp3"
        result = self.restore({"configuration.json": json.dumps(config)})
        self.assertTrue(result["warnings"])
        self.stop()
        self.start()
        self.assertEqual(json.loads(self.archive["configuration.json"]), config)
        self.stop()
        for name in ("startup.mp3", "quack.mp3", "floppy.mp3"):
            (self.data / name).write_bytes(b"synthetic stock")
        self.start()
        self.assertEqual(json.loads(self.archive["configuration.json"]), config)

    def test_eighth_alarm_and_three_slot_backup_migration(self):
        api = self.base.split("configuration/")[0]
        fields = dict(index=7, enabled=1, hour=14, minute=39, weekdays=0x1F,
                      volume=3, oneTime=0, gradualVolume=1, sunrise=1,
                      label="Réveil", sound="/downloaded/test.mp3")
        with urlopen(api + "alarm", urlencode(fields).encode(), timeout=5) as response:
            self.assertTrue(json.load(response)["ok"])
        self.stop()
        self.start()
        config = json.loads(self.archive["configuration.json"])
        with urlopen(self.base.split("configuration/")[0] + "state", timeout=5) as response:
            alarms = json.load(response)["alarms"]
        self.assertEqual(len(alarms), 8)
        self.assertEqual(alarms[7], {k: v for k, v in fields.items() if k != "index"})
        self.assertEqual(config["alarms"][7], alarms[7])
        config["alarms"] = config["alarms"][:4]
        self.restore({"configuration.json": json.dumps(config)}, 400)
        config["alarms"] = config["alarms"][:3]
        config["alarms"][2]["label"] = "Legacy"
        for version in (3, 2):
            config["version"] = version
            self.restore({"configuration.json": json.dumps(config)})
            self.stop()
            self.start()
            migrated = json.loads(self.archive["configuration.json"])["alarms"]
            self.assertEqual(migrated[:3], config["alarms"])
            self.assertEqual([a["hour"] for a in migrated[3:]], [10, 11, 12, 13, 14])
            self.assertFalse(any(a["enabled"] for a in migrated[3:]))

    def test_named_countdowns_are_independent_and_only_defaults_restart(self):
        def timers(resource="state"):
            with urlopen(self.base.split("configuration/")[0] + resource, timeout=5) as response:
                data = json.load(response)
            self.assertEqual(data["timer"], data["timers"][0])
            return data["timers"]

        def action(operation, **fields):
            payload = dict(action=operation, minutes=2, volume=2, sound="/downloaded/test.mp3")
            payload.update(fields)
            url = self.base.split("configuration/")[0] + "timer"
            with urlopen(url, urlencode(payload).encode(), timeout=5) as response:
                self.assertTrue(json.load(response)["ok"])

        action("start", index=2, label="Thé", minutes=3)
        action("start", label="Break")  # no index: original timer
        self.assertEqual([t["active"] for t in timers("status")], [True, False, True])
        action("cancel")  # a legacy client must not erase the name
        current = timers()
        self.assertEqual([t["active"] for t in current], [False, False, True])
        self.assertEqual([t["label"] for t in current], ["Break", "", "Thé"])
        self.assertTrue(120 < current[2]["remaining"] <= 180)
        for invalid in [dict(index=3), dict(index=2, label="é" * 13)]:
            with self.assertRaises(HTTPError) as error:
                action("start", **invalid)
            self.assertEqual(error.exception.code, 400)
        self.stop()
        self.start()
        current = timers()
        self.assertFalse(any(t["active"] or t["remaining"] for t in current))
        self.assertEqual([t["minutes"] for t in current], [2, 25, 3])
        self.assertEqual(current[2]["label"], "Thé")
        previous = self.archive
        config = json.loads(previous["configuration.json"])
        extra = config["settings"].pop("additionalTimers")
        config["settings"]["timer"].pop("label")
        self.restore({"configuration.json": json.dumps(config)})
        self.stop()
        self.start()
        self.assertEqual([t["label"] for t in timers()], ["", "", ""])
        config["settings"]["additionalTimers"] = extra[:1]
        self.restore({"configuration.json": json.dumps(config)}, 400)
        self.restore(previous)
        self.stop()
        self.start()
        self.assertEqual(timers(), current)

    def test_blank_profile_round_trip(self):
        config = json.loads(self.archive["configuration.json"])
        config["settings"].update(customClockFace="mine", loadingScreen="custom",
                                  brightness=3, showSeconds=True)
        sound = "/downloaded/test.mp3"
        config["settings"]["chime"]["sound"] = sound
        config["settings"]["timer"]["sound"] = sound
        for timer in config["settings"]["additionalTimers"]:
            timer["sound"] = sound
        config["settings"]["systemSounds"].update(startup=sound, floppy=sound)
        for i, alarm in enumerate(config["alarms"]):
            alarm.update(label=f"Réveil {i + 1}", minute=10 + i, sound=sound)
        config["mqtt"].update(host="local.invalid", username="clock",
                              sound="/downloaded/test.mp3", doNotDisturb=True)
        self.restore({"configuration.json": json.dumps(config)})
        self.stop()
        self.start()
        source = self.archive
        self.assertEqual(json.loads(source["configuration.json"]), config)
        self.stop()

        # Keep the original profile untouched. Only stock resources and
        # synthetic boot files are visible to the second device.
        self.live = self.root / "target" / "littlefs"
        self.live.mkdir(parents=True)
        self.start()
        for name in ("clockface/mine/clockface.json", "loading/custom/loading.json",
                     "downloaded/test.mp3", "screensaver/photo.jpg", "floppies/disk2.dsk"):
            self.assertNotIn(name, self.archive)
        result = self.restore(source)
        self.assertFalse(result["warnings"])
        self.stop()
        self.start()
        self.assertEqual(self.archive, source)  # all settings and every uncompressed byte

        # No built-in sounds in this fixture: the fallback must be the
        # actual downloaded sound, not a hard-coded but absent stock path.
        config["alarms"][0]["sound"] = "/downloaded/missing.mp3"
        result = self.restore({"configuration.json": json.dumps(config)})
        self.assertTrue(any("Alarm 1" in w and "/downloaded/test.mp3" in w
                            for w in result["warnings"]), result)
        self.stop()
        self.start()
        self.assertEqual(self.archive, source)

    def test_round_trip(self):
        for name in ["clockface/mine/image.png", "screensaver/photo.jpg",
                     "clockface/mine/clockface.json", "loading/custom/loading.json"]:
            self.assertIn(name, self.archive)
            (self.live / name).unlink()
        expected = self.archive
        result = self.restore(expected)
        self.assertTrue(any("kept /quack.mp3" in w for w in result["warnings"]))
        # Restore reconnects Wi-Fi; restarting also verifies durable state.
        self.stop()
        self.start()
        self.assertEqual(self.archive, expected)

    def test_legacy_merge_and_invalid_upload_retry(self):
        config = json.loads(self.archive["configuration.json"])
        config["version"] = 2
        config.pop("mqtt", None)  # v2 predates optional broker preferences
        legacy = {"configuration.json": json.dumps(config), "downloaded/new.mp3": b"new"}
        self.restore({**legacy, "unexpected": b"bad"}, 400)
        self.assertEqual(self.export(), self.archive)
        self.restore(legacy)
        self.assertEqual((self.live / "disk2.dsk").read_bytes(), b"original")
        self.assertEqual((self.live / "downloaded/test.mp3").read_bytes(), b"original")
        self.assertEqual((self.live / "downloaded/new.mp3").read_bytes(), b"new")

    def test_restore_destination_conflicts(self):
        (self.live / "loading/blocked").write_bytes(b"keep")
        before = self.export()
        base = {"configuration.json": before["configuration.json"],
                "downloaded/test.mp3": b"replacement"}
        overlap = {"loading/new": b"file", "loading/new/image.png": b"child"}
        for conflict in ({"loading/custom": b"would replace a directory"},
                         {"loading/blocked/image.png": b"blocked by a file"},
                         overlap, dict(reversed(list(overlap.items())))):
            for preview in (True, False):
                with self.subTest(paths=list(conflict), preview=preview):
                    self.restore({**base, **conflict}, 400, preview=preview)
                    self.assertEqual(self.export(), before)
                    self.assertFalse((self.live / ".maclock-restore").exists())
            result = self.restore({**base, **conflict}, query="?parts=2", preview=True)
            self.assertEqual(result["replace"], ["/downloaded/test.mp3"])

    def test_interrupted_restore_recovers_on_restart(self):
        previous = json.loads(self.archive["configuration.json"])
        previous["settings"]["brightness"] = 3
        self.stop()
        staging = self.live / ".maclock-restore"
        staging.mkdir()
        (self.live / "disk2.dsk").rename(staging / "old0")
        (self.live / "disk2.dsk").write_bytes(b"partial")
        (self.live / "disk3.dsk").write_bytes(b"new")
        (staging / "pending.json").write_text(json.dumps({
            "previous": json.dumps(previous),
            "files": [
                {"name": "floppies/disk2.dsk", "existed": True},
                {"name": "floppies/disk3.dsk", "existed": False},
            ],
        }))
        self.start()
        self.assertEqual(self.archive["floppies/disk2.dsk"], b"original")
        self.assertNotIn("floppies/disk3.dsk", self.archive)
        settings = json.loads(self.archive["configuration.json"])["settings"]
        self.assertEqual(settings["brightness"], 3)
        self.assertFalse(staging.exists())

    def test_invalid_wifi_country_is_rejected_before_install(self):
        config = json.loads(self.archive["configuration.json"])
        for country in ("12", "F1"):
            config["wifi"]["country"] = country
            for preview in (True, False):
                self.restore({"configuration.json": json.dumps(config),
                              "floppies/disk2.dsk": b"replacement"}, 400, preview=preview)
                self.assertEqual(self.export(), self.archive)
                self.assertFalse((self.live / ".maclock-restore").exists())
        config["wifi"]["country"] = "fr"
        self.restore({"configuration.json": json.dumps(config)}, preview=True)

    def test_late_settings_failure_reverts_files_and_preferences(self):
        # Fail an actual NVS write after appearance, alarm and touch writes,
        # not a validation error that should have been caught by preview.
        self.stop()
        self.start({"MACLOCK_TEST_FAIL_RESTORE_KEY": "wifi_country"})
        before = self.archive
        changed = json.loads(before["configuration.json"])
        changed["settings"]["brightness"] = 2
        changed["alarms"][0]["label"] = "Changed"
        changed["wifi"]["country"] = "DE"
        changed["touchCalibration"] = dict(minX=10, maxX=290, minY=3, maxY=210)
        self.restore({"configuration.json": json.dumps(changed),
                      "floppies/disk2.dsk": b"replacement",
                      "clockface/mine/new.png": b"new"}, 500)
        for _ in range(2):
            self.stop()
            self.start()
            self.assertEqual(self.archive, before)
            self.assertFalse((self.live / ".maclock-restore").exists())

    def test_panel_cache_revalidates_only_matching_build(self):
        page = self.base.split("/api/")[0] + "/"
        with urlopen(page, timeout=5) as res:
            tag = res.headers["ETag"]
            self.assertTrue(tag)
            self.assertIn("no-cache", res.headers["Cache-Control"])
            self.assertTrue(res.read())
        with self.assertRaises(HTTPError) as unchanged:
            urlopen(Request(page, headers={"If-None-Match": tag}), timeout=5)
        self.assertEqual(unchanged.exception.code, 304)
        self.assertEqual(unchanged.exception.read(), b"")
        with urlopen(Request(page, headers={"If-None-Match": '"older"'}), timeout=5) as res:
            self.assertEqual(res.status, 200)
            self.assertTrue(res.read())

    def test_pending_asset_batch_blocks_only_project_writes(self):
        # The simulator does not flash firmware. Reproduce the durable marker
        # left by an asset batch while the panel is serving requests again.
        marker = self.live / ".ota/index"
        marker.parent.mkdir()
        marker.write_bytes(b"synthetic transaction")
        api = self.base.split("configuration/")[0]
        manifest = self.archive["loading/custom/loading.json"]
        for route, fields in [
            ("loading/project", dict(name="custom", json=manifest)),
            ("clockface/project", dict(name="mine", json=self.archive["clockface/mine/clockface.json"])),
            ("loading/rename", dict(name="custom", to="changed")),
            ("loading/delete", dict(name="custom")),
            ("project/orphans", dict(kind="loading", name="custom")),
        ]:
            with self.subTest(route=route):
                with self.assertRaises(HTTPError) as response:
                    urlopen(api + route, urlencode(fields).encode(), timeout=4).close()
                with response.exception as denied:
                    self.assertEqual(denied.code, 409)
        for group in ("clockface", "loading"):
            body = (b'--pending\r\nContent-Disposition: form-data; name="file"; filename="icon.png"'
                    b'\r\nContent-Type: image/png\r\n\r\n' +
                    (self.data / "loading/macintosh/boot.png").read_bytes() + b'\r\n--pending--\r\n')
            request = Request(api + group + "/asset/upload?name=fresh", body,
                              {"Content-Type": "multipart/form-data; boundary=pending"})
            with self.assertRaises(HTTPError) as response:
                urlopen(request, timeout=4).close()
            self.assertEqual(response.exception.code, 409)
            self.assertFalse((self.live / group / "fresh").exists())
        self.restore(self.archive, 409)
        self.restore(self.archive, 409, query="?parts=4")
        self.restore(self.archive, 409, query="?parts=8")
        self.restore(self.archive, preview=True)
        self.restore(self.archive, query="?parts=2")
        self.assertEqual(self.export(), self.archive)
        self.assertFalse((self.live / ".maclock-restore").exists())
        self.assertEqual(marker.read_bytes(), b"synthetic transaction")
        marker.unlink()
        self.restore(self.archive, query="?parts=4")

    def test_update_conflicts_in_both_snapshots(self):
        for endpoint in ("status", "update/status"):
            with urlopen(self.base.split("configuration/")[0] + endpoint, timeout=4) as response:
                self.assertEqual(json.load(response)["update"].get("projectConflicts"), 0)

    def test_control_panel_contract(self):
        from scripts.check_control_panel import check
        check(self.base.split("/api/")[0])

    def test_mqtt_burst_and_discovery(self):
        # A local broker stub delivers multiple packets in a single socket read.
        api = self.base.split("/configuration/")[0]
        def status():
            with urlopen(api + "/status", timeout=3) as response:
                return json.load(response)["mqtt"]

        def publish(topic, payload):
            name = (base + "/" + topic).encode()
            body = len(name).to_bytes(2, "big") + name + payload
            assert len(body) < 128
            return bytes((0x30, len(body))) + body

        with socket.socket() as broker:
            broker.bind(("127.0.0.1", 0))
            broker.listen()
            broker.settimeout(4)
            config = f"enabled=1&host=127.0.0.1&port={broker.getsockname()[1]}&clearPassword=1"
            with urlopen(api + "/mqtt", data=config.encode(), timeout=3) as res:
                self.assertTrue(json.load(res)["ok"])
            with broker.accept()[0] as client:
                client.settimeout(3)
                self.assertEqual(client.recv(1024)[0], 0x10)
                client.sendall(bytes.fromhex("20020000"))
                received = bytearray()
                while b"homeassistant/device/" not in received:
                    packet = client.recv(16384)
                    self.assertTrue(packet)
                    received.extend(packet)
                base = status()["topicBase"]
                self.assertIn((base + "/availability").encode(), received)
                one = publish("notification/set", b'{"id":"a","message":"first"}')
                two = publish("notification/set", b'{"id":"b","message":"second"}')
                client.sendall(one + one + two)
                for _ in range(25):
                    actual = status()
                    if actual["pendingId"] == "b":
                        break
                    time.sleep(0.04)
                self.assertEqual((actual["currentId"], actual["pendingId"]), ("a", "b"))
                client.sendall(publish("notification/dismiss", b"1"))
                for _ in range(25):
                    actual = status()
                    if actual["currentId"] == "b":
                        break
                    time.sleep(0.04)
                self.assertEqual((actual["currentId"], actual["pendingId"]), ("b", ""))

                def wait_for(**fields):
                    for _ in range(60):
                        actual = status()
                        if all(actual[key] == value for key, value in fields.items()):
                            return
                        time.sleep(0.04)
                    self.fail(f"Expected {fields}, got {actual}")

                def beacon(identifier, timeout):
                    body = json.dumps(dict(id=identifier, message="test", timeout=timeout)).encode()
                    return publish("beacon/set", body)

                client.sendall(publish("notification/dismiss", b"1"))
                wait_for(currentId="", lastId="b", lastResult="dismissed")
                for invalid in (0, 3601):
                    client.sendall(beacon(f"invalid-{invalid}", invalid))
                    wait_for(lastId=f"invalid-{invalid}", lastResult="rejected", currentId="")
                # A rejected ID must be retryable. An unrelated error must not
                # erase the last completed notification's duplicate guard.
                client.sendall(two + beacon("invalid-3601", 3600))
                wait_for(currentId="invalid-3601", pendingId="")
                three = publish("notification/set", b'{"id":"c","message":"third"}')
                client.sendall(one + three + three)
                wait_for(currentId="invalid-3601", pendingId="c", lastId="a",
                         lastResult="superseded")

    def upload_file(self, route, name, data, status=200):
        body = (f'--fixture\r\nContent-Disposition: form-data; name="file"; filename="{name}"\r\n'
                'Content-Type: application/octet-stream\r\n\r\n').encode()
        request = Request(self.base.split("configuration/")[0] + route,
                          body + data + b"\r\n--fixture--\r\n",
                          {"Content-Type": "multipart/form-data; boundary=fixture"})
        try:
            response = urlopen(request, timeout=10)
        except HTTPError as exc:
            response = exc
        with response:
            result = json.load(response)
            self.assertEqual(response.status, status, result)
            return result

    def test_simulator_rejects_repeated_firmware_uploads(self):
        # The host exercises the HTTP route but must never activate firmware.
        for size in (1, 7, 1024):
            result = self.upload_file("update/firmware", "dummy.bin", bytes(size), 400)
            self.assertFalse(result["ok"])
            with urlopen(self.base.split("configuration/")[0] + "update/status", timeout=4) as response:
                update = json.load(response)["update"]
                self.assertFalse(update["busy"] or update["rebootRequired"])

    def test_sound_upload_publishes_only_on_confirmation(self):
        self.stop()
        self.start({"MACLOCK_TEST_ABORT_AFTER_END": "cancel.mp3",
                    "MACLOCK_TEST_SKIP_UPLOAD_END": "unfinished.mp3"})
        folder = self.live / "downloaded"
        neighbor = folder / ".maclock-sound-upload.tmp"
        neighbor.write_bytes(b"keep")
        fixture = b"ID3" + bytes(1234)  # synthetic header, no recording
        for name in ("cancel.mp3", "unfinished.mp3"):
            with self.subTest(name=name):
                self.upload_file("sound/upload", name, fixture, 400)
                self.assertFalse((folder / name).exists())
        self.upload_file("sound/upload", "invalid.mp3", b"invalid", 400)
        result = self.upload_file("sound/upload", "test.mp3", fixture, 201)
        self.assertEqual(result["path"], "/downloaded/test-2.mp3")
        self.assertEqual((folder / "test-2.mp3").read_bytes(), fixture)
        self.assertEqual((folder / "test.mp3").read_bytes(), b"original")
        self.assertEqual(neighbor.read_bytes(), b"keep")
        self.assertFalse(list(self.live.glob(".maclock-upload-*")))

    def test_rotary_seconds_round_trip_without_touchscreen(self):
        (self.live.parent / '.rotary-fixture').touch()
        for enabled in (1, 0):
            api = self.base.split("configuration/")[0]
            values = dict(language=0, brightness=12, hourFormat=0, showSeconds=1,
                          animationSpeed=0, colonBlink=0, continuousSeconds=enabled,
                          customClockFace="mine", loadingScreen="custom")
            with urlopen(api + "appearance", urlencode(values).encode(), timeout=5) as response:
                self.assertTrue(json.load(response)["ok"])
            self.stop()
            run = subprocess.run([
                os.environ["MACLOCK_SIMULATOR"], "--self-test", "rotary", "--touch-disconnected",
                "--data-dir", str(self.data), "--state-dir", str(self.live.parent),
            ], capture_output=True, timeout=30, text=True,
                env=dict(os.environ, http_proxy="http://127.0.0.1:1", https_proxy="http://127.0.0.1:1"))
            self.assertEqual(run.returncode, 0, run.stderr + run.stdout)
            self.assertIn(f"Continuous seconds: {enabled} -> {1 - enabled}", run.stdout)
            self.start()
            with urlopen(self.base.split("configuration/")[0] + "state", timeout=5) as response:
                saved = json.load(response)["appearance"]
            self.assertEqual(saved["continuousSeconds"], not enabled)
            self.assertEqual(saved["brightness"], 12)

    def test_virtual_flash_short_write_preserves_old_disk_and_allows_retry(self):
        self.stop()
        self.start({"MACLOCK_TEST_FREE_BYTES": "512"})
        route = "minivmac/upload?slot=disk2"
        before = self.export()
        plan = self.restore(before, preview=True)
        self.assertEqual(plan["available"], 512)
        self.assertFalse(plan["fits"])
        self.restore(before, 400)
        self.assertEqual(self.export(), before)
        result = self.upload_file(route, "too-big.dsk", bytes(1024), 400)
        self.assertIn("Could not write upload", result["message"])
        self.assertFalse(list(self.live.glob(".maclock-upload-*")))
        self.assertEqual(self.export(), before)
        self.upload_file(route, "fits.dsk", b"v" * 512)
        self.assertEqual((self.live / "disk2.dsk").read_bytes(), b"v" * 512)
        # Replacing the eight original bytes releases exactly that much space.
        self.assertEqual(self.restore(before, preview=True)["available"], len(b"original"))
        self.stop()
        self.start({"MACLOCK_TEST_FREE_BYTES": "0"})
        self.upload_file(route, "full.dsk", bytes(512), 400)
        self.assertEqual((self.live / "disk2.dsk").read_bytes(), b"v" * 512)

    def test_competing_multipart_upload_during_provisioning(self):
        self.stop()
        before = self.archive
        self.start({"MACLOCK_TEST_PROVISIONING": "1"})
        for slot, length in (("disk2", 512), ("rom", 128 * 1024)):
            with self.subTest(slot=slot):
                result = self.upload_file("minivmac/upload?slot=" + slot, "incoming.bin",
                                          bytes(length), 400)
                self.assertIn("Provisioning in progress", result["message"])
        self.assertFalse(list(self.live.glob(".maclock-upload-*")))
        self.assertEqual((self.live / "disk2.dsk").read_bytes(), b"original")
        self.assertFalse((self.live / "vMac.ROM").exists())
        self.stop()
        self.start()
        self.assertEqual(self.archive, before)
        self.upload_file("minivmac/upload?slot=disk2", "retry.dsk", bytes(512))
        self.assertEqual((self.live / "disk2.dsk").read_bytes(), bytes(512))

    def test_simulator_never_provisions_emulator_media(self):
        api = self.base.split("configuration/")[0] + "minivmac/"
        with urlopen(api + "files", timeout=4) as response:
            self.assertFalse(json.load(response)["provisioning"])
        for path in ("provision", "provision/cancel"):
            with self.assertRaises(HTTPError) as response:
                urlopen(api + path, b"", timeout=4).close()
            with response.exception as denied:
                self.assertEqual(denied.code, 404)
        self.assertEqual(self.export(), self.archive)

    def test_emulator_upload_requires_end_and_preserves_neighbors(self):
        self.stop()
        self.start({"MACLOCK_TEST_SKIP_UPLOAD_END": "unfinished.dsk",
                    "MACLOCK_TEST_ABORT_AFTER_END": "cancelled.dsk"})
        disk = self.live / "disk2.dsk"
        neighbors = [self.live / name for name in
                     ("disk2.dsk.previous", "disk2.dsk.upload", ".maclock-upload-0.bin")]
        for path in neighbors:
            path.write_bytes(b"keep")
        route = "minivmac/upload?slot=disk2"
        for name, size in (("bad.dsk", 513), ("cancelled.dsk", 512), ("unfinished.dsk", 512)):
            with self.subTest(name=name):
                self.upload_file(route, name, b"x" * size, 400)
                self.assertEqual(disk.read_bytes(), b"original")
                self.assertTrue(all(path.read_bytes() == b"keep" for path in neighbors))
        self.upload_file("minivmac/upload?slot=rom", "invalid.rom", b"x" * 512, 400)
        self.assertEqual((self.data / "vMac.ROM").read_bytes(), b"synthetic")
        replacement = bytes(range(256)) * 5760  # 1.44 MB, not subject to the 1 MiB image limit
        self.upload_file(route, "complete.dsk", replacement)
        self.assertEqual(disk.read_bytes(), replacement)
        self.assertTrue(all(path.read_bytes() == b"keep" for path in neighbors))
        self.assertFalse((self.live / ".maclock-upload-1.bin").exists())
        self.stop()
        self.start({"MACLOCK_TEST_FAIL_WRITE": "/.maclock-upload-1.bin"})
        self.upload_file(route, "failed.dsk", b"x" * 512, 400)
        self.assertEqual(disk.read_bytes(), replacement)
        self.assertFalse((self.live / ".maclock-upload-1.bin").exists())

    def test_cancel_after_file_end_does_not_commit_restore(self):
        self.stop()
        self.start({"MACLOCK_TEST_ABORT_AFTER_END": "backup.zip"})
        result = self.restore({"configuration.json": self.archive["configuration.json"],
                               "floppies/disk2.dsk": b"cancelled"}, 400, "?parts=32")
        self.assertIn("cancelled", result["message"])
        self.assertEqual(self.export(), self.archive)
        self.assertFalse((self.live / ".maclock-restore").exists())

    def test_incomplete_uploads_are_discarded(self):
        for fault, name in (("MACLOCK_TEST_ABORT_UPLOAD", "backup.zip"),
                            ("MACLOCK_TEST_FAIL_WRITE", "/.maclock-restore/new0")):
            self.stop()
            self.start({fault: name})
            before = self.archive
            self.restore({"configuration.json": before["configuration.json"],
                          "downloaded/test.mp3": b"partial"}, 400)
            self.assertEqual(self.export(), before)
            self.assertFalse((self.live / ".maclock-restore").exists())

    def test_runtime_diagnostics(self):
        url = self.base.split("configuration/")[0] + "diagnostics/runtime"
        with urlopen(url, timeout=5) as response:
            metrics = json.load(response)
        self.assertEqual((metrics["target"], metrics["unit"]), ("desktop", "us"))
        for key in ["tick", "loopGap", "httpPoll", "archiveStream"]:
            row = metrics["latency"][key]
            self.assertGreater(row["count"], 0)
            samples = [row[field] for field in ("p50", "p95", "p99", "max")]
            self.assertEqual(samples, sorted(samples))

    def test_locked_panel_blocks_sensitive_routes_before_writing(self):
        self.stop()
        self.start({"MACLOCK_TEST_LOCK_PANEL": "1"})
        api = self.base.split("configuration/")[0]
        for path, body in (("configuration/export", None),
                           ("project/orphans", None), ("project/orphans", b"confirm=test"),
                           ("minivmac/download?slot=disk2", None),
                           ("update/install", b""), ("update/reboot", b""),
                           ("mqtt", b"enabled=0&port=1883&clearPassword=1")):
            with self.subTest(path=path), self.assertRaises(HTTPError) as response:
                urlopen(api + path, data=body, timeout=3).close()
            with response.exception as denied:
                self.assertEqual(denied.code, 403)
        for preview in (True, False):
            with self.subTest(preview=preview):
                self.restore({"configuration.json": self.archive["configuration.json"],
                              "floppies/disk2.dsk": b"not allowed"}, 403, preview=preview)
        for route, filename in (("minivmac/upload?slot=disk2", "disk2.dsk"),
                                ("update/firmware", "firmware.bin")):
            body = (f'--test\r\nContent-Disposition: form-data; name="file"; '
                    f'filename="{filename}"\r\nContent-Type: application/octet-stream'
                    f'\r\n\r\nsynthetic\r\n--test--\r\n').encode()
            request = Request(api + route, body, {"Content-Type": "multipart/form-data; boundary=test"})
            with self.subTest(route=route), self.assertRaises(HTTPError) as response:
                urlopen(request, timeout=3).close()
            with response.exception as denied:
                self.assertEqual(denied.code, 403)
        with urlopen(api + "state", timeout=3) as response:
            self.assertFalse(json.load(response)["maintenanceAllowed"])
        self.assertEqual((self.live / "disk2.dsk").read_bytes(), b"original")
        self.assertFalse((self.live / ".maclock-restore").exists())

    def test_large_media_download_matches_streamed_archive(self):
        # Exercise several thousand chunk boundaries without physical media.
        body = bytes(range(256)) * 8192 + b"tail"
        (self.live / "disk2.dsk").write_bytes(body)
        url = self.base.split("configuration/")[0] + "minivmac/download?slot=disk2"
        with urlopen(url, timeout=10) as response:
            self.assertIn("disk2.dsk", response.headers["Content-Disposition"])
            self.assertEqual(response.read(), body)
        self.assertEqual(self.export()["floppies/disk2.dsk"], body)

    def test_selective_restore(self):
        config = json.loads(self.archive["configuration.json"])
        config["settings"]["brightness"] = 2
        changes = {"configuration.json": json.dumps(config),
                   "floppies/disk2.dsk": b"replacement", "downloaded/test.mp3": b"new"}
        self.restore(changes, 400, "?parts=0")
        self.restore(changes, 400, "?parts=128")
        self.restore(changes, 400, "?parts=2x")
        self.restore(changes, query="?parts=2")
        updated = self.export()
        self.assertEqual(updated["downloaded/test.mp3"], b"new")
        self.assertEqual(updated["floppies/disk2.dsk"], b"original")
        self.assertEqual(updated["configuration.json"], self.archive["configuration.json"])
        self.restore(changes, query="?parts=1")
        self.stop()
        self.start()
        self.assertEqual(self.archive["floppies/disk2.dsk"], b"original")
        self.assertEqual(json.loads(self.archive["configuration.json"])["settings"]["brightness"], 2)

    def test_archive_entry_limits(self):
        config = self.archive["configuration.json"]
        for count in (255, 256, 257):  # configuration counts as one entry
            entries = {"configuration.json": config}
            entries.update({f"downloaded/track-{i}.mp3": b"x" for i in range(count - 1)})
            preview = self.restore(entries, 400 if count > 256 else 200, preview=True)
            if count <= 256:
                self.assertEqual(len(preview["add"]), count - 1)
        for size in (65535, 65536, 65537):
            self.restore({"configuration.json": config.ljust(size, b" ")},
                         400 if size > 65536 else 200, preview=True)
        for length in (158, 159, 160):
            name = "downloaded/".ljust(length - 4, "a") + ".mp3"
            self.restore({"configuration.json": config, name: b"media"},
                         400 if length >= 160 else 200, preview=True)
        self.assertEqual(self.export(), self.archive)
        self.assertFalse((self.live / ".maclock-restore").exists())

    def test_restore_rechecks_capacity_after_preview(self):
        change = {"configuration.json": self.archive["configuration.json"],
                  "downloaded/test.mp3": b"x" * 80000}
        initial = self.restore(change, preview=True)
        self.assertTrue(initial["fits"])
        padding = self.live / "unrelated.bin"
        with padding.open("wb") as stream:
            stream.truncate(initial["available"] - initial["required"] + 1)
        tight = self.restore(change, preview=True)
        self.assertFalse(tight["fits"])
        self.assertEqual(tight["required"], tight["available"] + 1)
        self.restore(change, 400)
        self.assertEqual(self.export(), self.archive)
        self.assertFalse((self.live / ".maclock-restore").exists())
        selected = self.restore(change, query="?parts=1", preview=True)
        self.assertTrue(selected["fits"])  # excluded sound needs no staging
        self.assertEqual(selected["replace"], [])
        with padding.open("r+b") as stream:
            stream.truncate(padding.stat().st_size - 1)
        exact = self.restore(change, preview=True)
        self.assertEqual(exact["required"], exact["available"])
        self.assertTrue(exact["fits"])
        self.restore(change, query="?parts=2")
        self.assertEqual(self.export()["downloaded/test.mp3"], change["downloaded/test.mp3"])
        self.restore(change, query="?parts=1")

    def test_preview_is_read_only(self):
        before = self.archive
        changes = {"configuration.json": before["configuration.json"],
                   "floppies/disk2.dsk": b"keep original",
                   "downloaded/test.mp3": b"replacement", "downloaded/new.mp3": b"new"}
        preview = self.restore(changes, query="?parts=2", preview=True)
        self.assertEqual(preview["replace"], ["/downloaded/test.mp3"])
        self.assertEqual(preview["add"], ["/downloaded/new.mp3"])
        nested = dict(changes)
        nested["downloaded/album/a.mp3"] = nested.pop("downloaded/test.mp3")
        nested["downloaded/album/b.mp3"] = nested.pop("downloaded/new.mp3")
        other = self.restore(nested, query="?parts=2", preview=True)
        self.assertEqual(other["required"] - preview["required"], 8192)  # one new parent
        self.assertGreaterEqual(preview["required"], 14)
        self.assertGreaterEqual(preview["available"], preview["required"])
        self.assertFalse(preview["settings"])
        self.assertTrue(preview["fits"])
        self.assertEqual(self.export(), before)
        self.assertFalse((self.live / ".maclock-restore").exists())

    def test_mqtt_settings_round_trip_without_secrets(self):
        api = self.base.split("configuration/")[0]
        body = urlencode(dict(host="localhost", port=1984, username="clock",
                              enabled=0, password="synthetic-secret", clearPassword=0))
        with urlopen(api + "mqtt", body.encode(), timeout=4) as response:
            self.assertTrue(json.load(response)["ok"])
        self.assertNotIn(b"synthetic-secret", self.export()["configuration.json"])
        settings = json.loads(self.export()["configuration.json"])
        broker = settings["mqtt"]
        self.assertEqual((broker["host"], broker["port"], broker["username"]),
                         ("localhost", 1984, "clock"))
        self.assertNotIn("password", broker)
        broker["doNotDisturb"] = True
        broker["soundVolume"] = 40
        broker["password"] = "should not import"
        self.restore({"configuration.json": json.dumps(settings)}, 400)
        del broker["password"]
        broker["host"] = "different.invalid"
        self.restore({"configuration.json": json.dumps(settings)}, 409)
        broker["host"] = "localhost"
        self.restore({"configuration.json": json.dumps(settings)})
        self.stop()
        self.start()
        self.assertEqual(json.loads(self.archive["configuration.json"])["mqtt"], broker)
        with urlopen(self.base.split("configuration/")[0] + "state", timeout=4) as response:
            self.assertTrue(json.load(response)["mqtt"]["passwordSet"])
