# Clock design tools

**Design from a description** creates an unsaved 304 × 224 draft. Without
an endpoint it matches local keywords in the five panel languages for analog,
digital and LED clocks, light/dark palettes, seconds, blue/green or a hex
accent, and up to three fields (date, weather, temperature, city, weekday).
All layers remain editable. Choose Save to publish the draft.

For an optional AI service, enter an HTTPS endpoint (or HTTP on localhost)
that accepts a CORS POST with JSON `{ "prompt": "...", "vocabulary": {...} }`.
The service supplies the model and keeps any secret on its own server. The
browser omits credentials and sends no device information, project or images.
Only submit descriptions that you want to share with that service. The endpoint
and description are not saved. Return a JSON object such as:

```json
{
  "name": "Evening", "layout": "analog", "seconds": true,
  "background": "#101820", "ink": "#fcf8ee", "accent": "#e56444",
  "fields": ["date", "weather"]
}
```

Only `layout` is required: `digital`, `analog` or `segment`. Use six-digit hex
colors and up to three fields from the supplied vocabulary. The editor rejects
unexpected keys, image URLs and executable content, builds layers locally and
checks the project contract before offering to replace the current draft.
