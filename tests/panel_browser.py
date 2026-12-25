"""Opt-in browser checks against a disposable headless Maclock, not a live clock."""
import io
import os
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
