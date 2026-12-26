"""Opt-in browser checks against a disposable headless Maclock, not a live clock."""
import io
import os
from pathlib import Path
import random
import unittest
from urllib.parse import urlsplit
import zipfile

from playwright.sync_api import expect, sync_playwright
import test_configuration_backup as fixtures


def tab_to(page, selector, limit=40):
    for _ in range(limit):
        if page.locator(selector + ":focus").count():
            return
        page.keyboard.press("Tab")
    raise AssertionError(f"Tab never reached {selector}")


class PanelBrowser(unittest.TestCase):
    def setUp(self):
        if not os.getenv("MACLOCK_SIMULATOR"):
            self.fail("Set MACLOCK_SIMULATOR to the desktop executable")
        self.device = fixtures.BackupTests("test_round_trip")
        self.addCleanup(self.device.doCleanups)
        self.device.setUp()
        self.base = self.device.base.split("/api/")[0]
        driver = sync_playwright().start()
        self.addCleanup(driver.stop)
        self.browser = driver.chromium.launch(executable_path=os.getenv("MACLOCK_CHROME"))
        self.addCleanup(self.browser.close)

    def panel(self, language, width):
        page = self.browser.new_page(viewport={"width": width, "height": 700},
                                     reduced_motion="reduce")
        page.set_default_timeout(4000)
        self.addCleanup(page.close)

        def local_only(route):
            request = route.request
            if not request.url.startswith(self.base + "/"):
                route.abort()
            elif urlsplit(request.url).path == "/api/state":
                response = route.fetch()
                state = response.json()
                state["appearance"]["language"] = language
                route.fulfill(response=response, json=state)
            else:
                route.continue_()

        page.route("**/*", local_only)
        page.goto(self.base)
        page.locator(".app-launcher").wait_for()
        return page

    def test_narrow_translated_windows(self):
        issues = []
        for width in (320, 360):
            for language, code in enumerate(("en", "fr", "es", "de", "it")):
                page = self.panel(language, width)
                expect(page.locator("html")).to_have_attribute("lang", code)
                apps = page.locator(".desktop-app").evaluate_all("items => items.map(el => el.dataset.app)")
                self.assertEqual(len(apps), 16)
                for name in ["launcher", *apps]:
                    if name != "launcher":
                        page.locator(f'[data-app="{name}"]').press("Enter")
                        expect(page.locator(".active-window-slot h2[tabindex]")).to_be_focused()
                    result = page.evaluate("""async () => {
                      await document.fonts.ready;
                      await new Promise(resolve => requestAnimationFrame(() => requestAnimationFrame(resolve)));
                      const nodes = [document.documentElement, ...document.querySelectorAll(
                        '.menu-bar, .mac-window, .mac-window__body, .app-grid, .desktop-app, .panel-form, .mac-button, .face-editor__preview')];
                      const overflow = nodes.filter(el => el.clientWidth && el.scrollWidth > el.clientWidth + 1)
                        .map(el => [el.className || el.tagName, el.scrollWidth - el.clientWidth]);
                      const style = getComputedStyle(document.querySelector('.mac-window'));
                      return { overflow, motion: matchMedia('(prefers-reduced-motion: reduce)').matches,
                        duration: parseFloat(style.transitionDuration), scroll: getComputedStyle(document.documentElement).scrollBehavior };
                    }""")
                    self.assertTrue(result["motion"])
                    self.assertLessEqual(result["duration"], 0.001)
                    self.assertEqual(result["scroll"], "auto")
                    if name in ("faceEditor", "loadingEditor"):
                        bounds = page.locator(".face-editor__main-canvas").bounding_box()
                        self.assertGreater(bounds["width"], 240)
                        self.assertLessEqual(bounds["x"] + bounds["width"], width)
                        self.assertAlmostEqual(bounds["height"], bounds["width"] * 224 / 304, delta=1)
                    if result["overflow"]:
                        issues.append((width, code, name, result["overflow"]))
                    if name != "launcher":
                        page.keyboard.press("Escape")
                        expect(page.locator(f'[data-app="{name}"]')).to_be_focused()
                page.close()
        self.assertFalse(issues, issues)

    def test_editor_studio(self):
        page = self.panel(0, 1080)
        page.on("dialog", lambda dialog: dialog.accept())
        errors = []
        page.on("pageerror", lambda error: errors.append(str(error)))
        page.locator('[data-app="faceEditor"]').press("Enter")
        expect(page.locator(".face-editor__main-canvas")).to_be_visible()
        shop = page.locator("details").filter(has=page.get_by_text("Face shop", exact=True))
        shop.locator("summary").click()
        expect(shop.locator("canvas")).to_be_visible()
        shop.get_by_role("button", name="Install", exact=True).click()
        expect(shop.get_by_role("status")).to_contain_text("Installed as paper")
        self.assertIn("clockface/paper/clockface.json", self.device.export())
        shop.locator("summary").click()
        designer = page.locator("details").filter(has=page.get_by_text("Design from a description", exact=True))
        designer.locator("summary").click()
        designer.locator("textarea").fill("Digital blue night clock with date")
        designer.get_by_role("button", name="Create draft").click()
        designer.locator("summary").click()
        widgets = page.locator("details").filter(has=page.get_by_text("Live widgets", exact=True))
        widgets.locator("summary").click()
        widgets.locator("select").first.select_option("timer_remaining")
        widgets.get_by_role("button").click()
        selected = page.locator(".face-editor__properties summary").filter(has_text="timer_remaining")
        expect(selected).to_have_count(1)
        page.keyboard.press("Control+z")
        expect(selected).to_have_count(0)
        page.keyboard.press("Control+Shift+z")
        expect(selected).to_have_count(1)
        self.assertEqual(errors, [])

    def test_saver_studio_and_time_slots(self):
        page = self.panel(0, 360)
        errors = []
        page.on("pageerror", lambda error: errors.append(str(error)))
        page.locator('[data-app="alarms"]').press("Enter")
        expect(page.locator(".alarm-card")).to_have_count(8)
        with page.expect_response(lambda r: r.url.endswith("/api/alarm")) as saved:
            page.locator('.alarm-card input[type=text]').last.fill("Weekend")
        self.assertTrue(saved.value.ok)
        page.keyboard.press("Escape")
        page.locator('[data-app="timer"]').press("Enter")
        timers = page.locator(".timer-grid .alarm-card")
        expect(timers).to_have_count(3)
        for index in (0, 2):
            timers.nth(index).get_by_role("button", name="Start", exact=True).click()
            expect(timers.nth(index).locator(".timer-display")).to_have_class("timer-display active")
        expect(timers.nth(1).locator(".timer-display")).to_have_class("timer-display")
        timers.first.get_by_role("button", name="Cancel", exact=True).click()
        expect(timers.first.locator(".timer-display")).to_have_class("timer-display")
        expect(timers.last.locator(".timer-display")).to_have_class("timer-display active")
        page.keyboard.press("Escape")
        page.locator('[data-app="screensaver"]').press("Enter")
        page.get_by_role("button", name="Screensaver editor", exact=False).first.click()
        studio = page.locator("fieldset.studio")
        expect(studio.locator("canvas")).to_be_visible()
        expect(studio.locator(".layer")).to_have_count(3)
        studio.get_by_role("button", name="Add", exact=False).first.click()
        expect(studio.locator(".layer")).to_have_count(4)
        studio.locator(".settings select").first.select_option("1")
        with page.expect_response(lambda r: r.url.endswith("/api/screensaver") and
                                  "Maclock" in (r.request.post_data or "")) as saved:
            studio.locator('input[type=text]').fill("Maclock")
        self.assertTrue(saved.value.ok)
        studio.get_by_role("button", name="Animate", exact=True).click()
        expect(studio.get_by_role("button", name="Start positions")).to_be_visible()
        self.assertLessEqual(studio.evaluate("el => el.scrollWidth - el.clientWidth"), 1)
        with page.expect_response(lambda r: r.url.endswith("/api/screensaver") and
                                  "launch" in (r.request.post_data or "")) as launched:
            studio.get_by_role("button", name="Launch now", exact=True).click()
        self.assertTrue(launched.value.ok)
        self.assertEqual(errors, [])

    def test_navigation_preferences(self):
        page = self.panel(0, 320)
        page.locator('[data-app="appearance"]').press("Enter")
        pane = page.locator('details[data-section="navigation"]')
        pane.locator("summary").click()
        rows = pane.locator("[data-page]")
        expect(rows.first).to_have_attribute("data-page", "timer")
        expect(rows.first.get_by_role("button").first).to_be_disabled()
        expect(rows.last.get_by_role("button").last).to_be_disabled()
        expect(pane.locator('[data-page="rss"]')).to_have_count(0)
        expect(pane.locator('[data-page="home"]')).to_have_count(0)
        month = pane.locator('[data-page="month"]')
        month.get_by_role("button").first.click()
        month.get_by_role("checkbox").uncheck()
        pane.locator('[name="timeout"]').fill("45")
        pane.locator('[name="overlay"]').fill("5")
        pane.locator('[name="rotary"]').uncheck()
        with page.expect_response(lambda r: r.url.endswith("/api/plus/navigation")
                                  and r.request.method == "POST") as saved:
            pane.get_by_role("button", name="Save", exact=True).click()
        self.assertTrue(saved.value.ok)
        page.keyboard.press("Escape")
        page.locator('[data-app="appearance"]').press("Enter")
        pane.locator("summary").click()
        expect(rows.nth(1)).to_have_attribute("data-page", "month")
        expect(month.get_by_role("checkbox")).not_to_be_checked()
        saved = page.request.get(self.base + "/api/plus/navigation").json()
        self.assertIn("home", saved["favorites"])
        self.assertEqual(saved["order"][2], "agenda")
        expect(pane.locator('[name="timeout"]')).to_have_value("45")
        expect(pane.locator('[name="overlay"]')).to_have_value("5")
        expect(pane.locator('[name="rotary"]')).not_to_be_checked()
        self.assertLessEqual(pane.evaluate("el => el.scrollWidth - el.clientWidth"), 1)

    def test_mirror_icon_themes(self):
        page = self.panel(0, 1000)
        workshop = self.browser.new_page()
        workshop.goto((Path(__file__).resolve().parents[1] / "docs/icones-maclock.html").as_uri() + "#mirror")

        # Grid positions can be fractional. Align both icons before capturing
        # so Chrome doesn't include a different extra row or column.
        def capture(icon):
            icon.evaluate("el => el.setAttribute('data-capture', '')")
            try:
                return icon.screenshot(style="""
                    [data-capture] {
                        position: fixed; top: 0; left: 0; z-index: 9999;
                        background-color: white !important;
                    }
                """)
            finally:
                icon.evaluate("el => el.removeAttribute('data-capture')")

        for theme, choice in (("classic", "Mac en direct"), ("mini", "Aperçu en direct")):
            page.locator('[data-app="appearance"]').press("Enter")
            page.locator(f'input[name="iconSet"][value="{theme}"]').check()
            page.keyboard.press("Escape")
            actual = page.locator('[data-app="mirror"] > :first-child')
            expected = workshop.locator(".choice").filter(has_text=choice).locator("svg")
            self.assertEqual(capture(actual), capture(expected), theme)

    def test_mirror_integer_zoom(self):
        page = self.panel(1, 320)
        page.locator('[data-app="mirror"]').press("Enter")
        pane = page.locator('[data-section="mirror"]')
        canvas = pane.locator("canvas")
        expect(pane.get_by_role("checkbox")).to_be_enabled()
        for width, scale in [(320, 1), (579, 1), (801, 2), (1121, 3)]:
            page.set_viewport_size({"width": width, "height": 900})
            expect(canvas).to_have_css("width", f"{304 * scale}px")
            expect(canvas).to_have_css("height", f"{224 * scale}px")
            expect(canvas).to_have_css("image-rendering", "pixelated")
            self.assertLessEqual(canvas.bounding_box()["x"] + 304 * scale, width)

        pane.get_by_role("checkbox").check()
        for scale in (1, 2, 3):
            # The device consumes each remote press and release on separate
            # loop ticks. Wait for a fresh frame before sending another tap.
            with page.expect_response(lambda r: r.url.endswith("/api/plus/mirror") and r.ok):
                pane.get_by_role("button", name=f"{scale}×", exact=True).click()
            expect(canvas).to_have_css("transition-property", "none")
            expect(canvas).to_have_css("width", f"{304 * scale}px")
            bounds = canvas.bounding_box()
            self.assertEqual((bounds["width"], bounds["height"]), (304 * scale, 224 * scale))
            with page.expect_response(lambda r: r.url.endswith("/api/plus/tap")) as response:
                page.mouse.click(int(bounds["x"] + .5) + 52 * scale,
                                 int(bounds["y"] + .5) + 79 * scale)
            self.assertEqual(response.value.request.post_data, "x=52&y=79")
            self.assertTrue(response.value.ok, (scale, response.value.status))
        page.set_viewport_size({"width": 320, "height": 700})
        expect(canvas).to_have_css("width", "912px")
        self.assertLessEqual(page.evaluate("document.documentElement.scrollWidth"), 320)
        pane.get_by_role("button", name="Auto", exact=True).click()
        expect(canvas).to_have_css("width", "304px")

    def test_mirror_physical_controls(self):
        page = self.panel(1, 320)
        page.locator('[data-app="mirror"]').press("Enter")
        pane = page.locator('[data-section="mirror"]')
        allow = pane.get_by_role("checkbox")
        expect(allow).to_be_enabled()
        canvas = pane.locator("canvas").bounding_box()
        touch = pane.get_by_role("button", name="Touch", exact=True)
        expect(touch).to_be_disabled()
        self.assertLessEqual(touch.bounding_box()["y"] + touch.bounding_box()["height"], canvas["y"])
        for key in ("clock", "alarm", "left", "right"):
            button = pane.locator(f'[data-control="{key}"]')
            expect(button).to_be_disabled()
            self.assertGreaterEqual(button.bounding_box()["y"], canvas["y"] + canvas["height"])
        allow.check()

        def command(key, action):
            with page.expect_response(lambda r: r.url.endswith("/api/plus/control")) as reply:
                action()
            self.assertEqual(reply.value.request.post_data, "command=" + key)
            self.assertTrue(reply.value.ok)

        command("touch", touch.click)
        command("left", pane.locator('[data-control="left"]').click)
        wheel = pane.locator(".mirror-wheel")
        wheel.hover()
        command("right", lambda: page.mouse.wheel(0, -100))
        dial = wheel.locator(".dial")
        dial.hover()
        box = dial.bounding_box()
        page.mouse.down()
        command("left", lambda: page.mouse.move(box["x"] + 25, box["y"] + 42))
        page.mouse.up()
        command("right", pane.locator('[data-control="right"]').click)
        command("alarm", pane.locator('[data-control="alarm"]').click)
        allow.uncheck()
        expect(touch).to_be_disabled()

    def test_mirror_from_desktop(self):
        page = self.panel(1, 320)
        icon = page.locator('[data-app="mirror"]')
        expect(icon).to_contain_text("Miroir de l’écran")
        icon.press("Enter")
        expect(page).to_have_url(self.base + "/#mirror")
        pane = page.locator('[data-section="mirror"]')
        allow = pane.get_by_role("checkbox")
        expect(allow).to_be_enabled()
        expect(allow).not_to_be_checked()
        allow.check()
        with page.expect_response(lambda r: r.url.endswith("/api/plus/tap")) as response:
            pane.locator("canvas").click(position={"x": 20, "y": 20})
        self.assertTrue(response.value.ok)
        page.keyboard.press("Escape")
        expect(icon).to_be_focused()
        page.goto(self.base + "/#mirror")
        expect(allow).to_be_enabled()
        expect(allow).not_to_be_checked()
        page.keyboard.press("Escape")
        page.locator('[data-app="plus"]').press("Enter")
        expect(page.locator(".plus-app")).to_be_visible()
        expect(pane).to_have_count(0)

    def test_jukebox_only_lists_its_own_music(self):
        self.device.stop()
        folder = self.device.live / "jukebox"
        folder.mkdir()
        frame = b"\xff\xfb\x90\x64" + bytes(413)
        (folder / "song.mp3").write_bytes(frame)
        (folder / "empty.mp3").write_bytes(b"")
        (self.device.live / "quack.mp3").write_bytes(frame)
        self.device.start()
        self.base = self.device.base.split("/api/")[0]
        page = self.panel(1, 320)
        page.locator('[data-app="plus"]').press("Enter")
        pane = page.locator('details[data-section="jukebox"]')
        pane.locator("summary").click()
        pane.get_by_role("button", name="+ MP3").click()
        expect(pane.locator("option")).to_have_count(1)
        expect(pane.locator("select")).to_have_value("/jukebox/song.mp3")
        pane.get_by_role("button", name="Enregistrer").click()
        expect(pane.locator("output")).to_contain_text("Terminé")

    def test_plus_workflows(self):
        page = self.panel(1, 320)
        errors = []
        page.on("pageerror", lambda error: errors.append(str(error)))
        page.locator('[data-app="plus"]').press("Enter")
        expect(page.locator(".plus-app")).to_be_visible()
        for name in ("floppy", "rotation", "pomodoro", "history", "world", "countdown", "theme", "jukebox",
                     "live", "variables", "dashboard", "webhooks", "notifications",
                     "calendar", "rss", "rss2"):
            with self.subTest(section=name):
                pane = page.locator(f'details[data-section="{name}"]')
                pane.locator("summary").click()
                if name == "live":
                    expect(pane.locator("strong")).to_contain_text("LIVE")
                else:
                    expect(pane.locator("footer button").last).to_be_enabled()
                    if name == "jukebox":
                        expect(pane.get_by_role("button", name="+ MP3")).to_be_disabled()
                        expect(pane).to_contain_text("/jukebox")
                    if name == "floppy":
                        pane.locator("select").first.select_option("timer")
                        pane.locator("input").fill("14")
                        pane.get_by_role("button", name="Enregistrer").click()
                        expect(pane.locator("output")).to_contain_text("Terminé")
                        pane.get_by_role("button", name="Recharger").click()
                        expect(pane.locator("input")).to_have_value("14")
                overflow = pane.evaluate("el => el.scrollWidth - el.clientWidth")
                self.assertLessEqual(overflow, 1, name)
                pane.locator("summary").click()
        self.assertEqual(errors, [])

    def test_randomized_weather_images(self):
        page = self.panel(0, 1000)
        page.evaluate("localStorage.setItem('maclock.face-editor.last-face', 'macintosh')")
        page.locator('[data-app="faceEditor"]').press("Enter")
        expect(page.locator(".face-editor__status")).to_contain_text("Loaded macintosh")
        page.locator(".face-editor__menu > button").nth(3).click()
        menu = page.locator(".face-editor__availability")
        hour_format = menu.locator('select:has(option[value="1"])')
        # Native select navigation differs on macOS. Check that the editor
        # leaves both keys to the browser, regardless of how it opens the popup.
        hour_format.focus()
        for key in ("ArrowDown", "ArrowUp"):
            self.assertTrue(hour_format.evaluate("""(select, key) =>
                select.dispatchEvent(new KeyboardEvent("keydown", {key, bubbles: true, cancelable: true}))
            """, key))
        hour_format.select_option("1")
        expect(hour_format).to_have_value("1")
        hour_format.select_option("0")
        available = menu.get_by_role("checkbox", name="Weather available")
        available.uncheck()
        # Compose each expected crop from the actual background with the
        # weather layer hidden, and the corresponding project-local PNG.
        page.evaluate("""async () => {
          const preview = document.querySelector(".face-editor__main-canvas").getContext("2d");
          const background = preview.getImageData(267, 164, 12, 12);
          const expected = {};
          for (const key of ["sunny", "cloudy", "rainy"]) {
            const response = await fetch('/api/clockface/asset?face=macintosh&name=' + key + '.png');
            const icon = await createImageBitmap(await response.blob());
            const ctx = new OffscreenCanvas(12, 12).getContext("2d");
            ctx.putImageData(background, 0, 0);
            ctx.drawImage(icon, 0, 0);
            expected[key] = ctx.getImageData(0, 0, 12, 12).data;
          }
          window.weatherMatches = key => {
            const pixels = preview.getImageData(267, 164, 12, 12).data;
            return pixels.every((value, i) => value === expected[key][i]);
          };
        }""")
        available.check()
        weather = menu.locator("select:has(option[value=sunny])")
        sequence = ["sunny", "cloudy", "rainy"] * 3
        random.Random(42).shuffle(sequence)
        for key in sequence:
            weather.select_option(key)
            page.wait_for_function("key => weatherMatches(key)", arg=key)

    def test_missing_module_preserves_the_icon_artwork(self):
        page = self.panel(0, 1000)
        page.evaluate("localStorage.setItem('maclock.loading-editor.last-screen', 'macintosh')")
        page.locator('[data-app="loadingEditor"]').press("Enter")
        page.locator(".face-editor__main-canvas").wait_for()
        page.evaluate("""() => {
          window.modulePixels = () => {
            const context = document.querySelector(".face-editor__main-canvas").getContext("2d");
            return Array.from(new Uint32Array(context.getImageData(8, 184, 32, 32).data.buffer));
          };
        }""")
        mask = page.evaluate("""async () => {
          const response = await fetch('/api/loading/asset?name=plugin_0x18.png&screen=macintosh');
          const icon = await createImageBitmap(await response.blob());
          const ctx = new OffscreenCanvas(32, 32).getContext('2d');
          ctx.drawImage(icon, 0, 0);
          return Array.from(new Uint32Array(ctx.getImageData(0, 0, 32, 32).data.buffer));
        }""")
        # The background has black pixels too. Wait for the complete
        # opaque icon, not just an arbitrary number of dark pixels.
        page.wait_for_function("""mask => {
          const pixels = modulePixels();
          return mask.every((ink, i) => !ink || pixels[i] === ink);
        }""", arg=mask)
        original = page.evaluate("modulePixels()")
        page.locator(".face-editor__menu > button").nth(3).click()
        codec = page.locator(".face-editor__availability label").filter(has_text="0x18").locator("input")
        codec.uncheck()
        page.wait_for_function("modulePixels().includes(0xff0000ff)")
        missing = page.evaluate("modulePixels()")
        # RGBA on Chromium's little-endian hosts. Only opaque black changes
        # on this stock icon; its white fill and transparent corners survive.
        expected = [0xff0000ff if ink == 0xff000000 else pixel
                    for pixel, ink in zip(original, mask)]
        self.assertEqual(missing.count(0xff0000ff), expected.count(0xff0000ff))
        self.assertEqual(sum(a != b for a, b in zip(missing, expected)), 0)
        codec.check()
        self.assertEqual(sum(a != b for a, b in zip(page.evaluate("modulePixels()"), original)), 0)

    def test_keyboard_restore_and_retry(self):
        page = self.panel(1, 360)
        icon = '[data-app="backup"]'
        tab_to(page, icon)
        page.keyboard.press("Enter")
        expect(page.locator(".active-window-slot h2[tabindex]")).to_be_focused()
        choose = ".backup-action .mac-button.secondary"
        tab_to(page, choose)
        with page.expect_file_chooser() as picker:
            page.keyboard.press("Enter")
        body = io.BytesIO()
        with zipfile.ZipFile(body, "w") as archive:
            for name, value in self.device.archive.items():
                archive.writestr(name, value)
        picker.value.set_files({"name": "fixture.zip", "mimeType": "application/zip",
                                "buffer": body.getvalue()})
        dialog = page.get_by_role("alertdialog")
        expect(dialog).to_be_visible()
        expect(dialog.locator("button").first).to_be_focused()
        boxes = dialog.get_by_role("checkbox")
        expect(boxes).to_have_count(7)
        page.keyboard.press("Tab")
        expect(dialog.locator("button").last).to_be_focused()
        page.keyboard.press("Tab")
        for index in range(7):
            expect(boxes.nth(index)).to_be_focused(timeout=500)
            page.keyboard.press("Space")
            expect(boxes.nth(index)).not_to_be_checked()
            page.keyboard.press("Tab")
        expect(dialog.locator("button").first).to_be_focused()
        expect(dialog.locator("button").last).to_be_disabled()
        page.keyboard.press("Shift+Tab")
        expect(boxes.last).to_be_focused()
        page.keyboard.press("Space")
        tab_to(page, ".confirm-actions button.danger")
        # Simulate one failed preview. Retry without dismissing or importing.
        page.route("**/api/configuration/preview?*", lambda r: r.fulfill(
            status=503, json={"ok": False}), times=1)
        with page.expect_response("**/api/configuration/preview?*") as failed:
            page.keyboard.press("Enter")
        self.assertEqual(failed.value.status, 503)
        expect(dialog.locator("button").last).to_be_enabled()
        tab_to(page, ".confirm-actions button.danger")
        page.keyboard.press("Enter")
        expect(dialog.locator("summary")).to_have_count(2)
        tab_to(page, ".classic-confirm summary")
        page.keyboard.press("Escape")
        expect(dialog).to_be_hidden()
        expect(page.locator(choose)).to_be_focused()
        page.keyboard.press("Escape")
        expect(page.locator(icon)).to_be_focused()
        self.assertEqual(self.device.export(), self.device.archive)


if __name__ == "__main__":
    unittest.main()
