"""Check the real panel contract against an explicitly selected simulator."""
import io
import json
import sys
from urllib.request import urlopen
import zipfile


def check(base):
    def fetch(path, body=None):
        with urlopen(base.rstrip("/") + "/api/" + path, data=body, timeout=10) as res:
            return res.read()

    state = json.loads(fetch("state"))
    if "loadingScreen" not in state["appearance"]:
        raise ValueError("Missing appearance.loadingScreen")
    if "macintosh" not in json.loads(fetch("loading/list"))["screens"]:
        raise ValueError("Missing Macintosh boot project")
    project = json.loads(fetch("loading/project?name=macintosh"))
    modules = [obj for obj in project["objects"] if obj["id"] == "module"]
    if (len(modules) != 1 or modules[0]["template"] != "plugin_{i2c}.png"
            or project["sound_volume"] != 60):
        raise ValueError("Unexpected boot project")
    with zipfile.ZipFile(io.BytesIO(fetch("configuration/export"))) as archive:
        if archive.testzip() is not None:
            raise ValueError("Backup CRC mismatch")
        if json.loads(archive.read("loading/macintosh/loading.json")) != project:
            raise ValueError("Backup and live boot project differ")
        json.loads(archive.read("configuration.json"))
    if not json.loads(fetch("loading/preview", b"screen=macintosh"))["ok"]:
        raise ValueError("Loading preview failed")


if __name__ == "__main__":
    check(sys.argv[1] if len(sys.argv) > 1 else "http://127.0.0.1:8088")
