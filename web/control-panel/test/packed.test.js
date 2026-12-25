import test from "node:test";
import assert from "node:assert/strict";
import { packedModule } from "../scripts/pack-locales.mjs";
import { languageCodes, translationKeys, translate } from "../src/i18n.js";

test("packed panel preserves every localized value, arrays and substitutions", async () => {
  const packed = await import("data:text/javascript," + encodeURIComponent(packedModule()));
  for (const [locale] of languageCodes.entries()) {
    for (const key of [...translationKeys, "unknown_key"]) {
      const args = [locale, key, { title: "Test", project: "Boot" }];
      assert.deepEqual(packed.translate(...args), translate(...args), key);
    }
  }
});
