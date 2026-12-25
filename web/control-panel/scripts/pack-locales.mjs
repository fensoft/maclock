import { languageOptions, languageCodes, translate, translationKeys } from "../src/i18n.js";

// Resolve precedence and fallbacks at build time. Store each key only once.
export function packedModule() {
  const rows = Object.fromEntries([...translationKeys].map(key => [
    key, languageCodes.map((_, locale) => translate(locale, key)),
  ]));
  return `
    export const languageOptions = ${JSON.stringify(languageOptions)};
    export const languageCodes = ${JSON.stringify(languageCodes)};
    const rows = ${JSON.stringify(rows)};
    export function translate(language, key, replacements = {}) {
      let text = rows[key]?.[language] ?? rows[key]?.[0] ?? key;
      if (typeof text !== "string") return text;
      for (const [name, value] of Object.entries(replacements))
        text = text.replaceAll("{" + name + "}", String(value));
      return text;
    }
  `;
}
