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

## Face shop

The four bundled designs work offline. To load another collection enter
an HTTPS catalog URL and click Load. The URL must permit CORS GET requests.
Use a JSON object with a `faces` array of 1–24 designs in the format above
(up to 32 KiB). For example:

```json
{"faces":[{"name":"Sunrise","layout":"digital","accent":"#df7128","fields":["date"]}]}
```

The preview uses the same layers and fonts as the editor. **Install** creates
a new project without overwriting an existing ID or switching the active face.
**Edit** starts an independent draft. Clear the URL and select Built-in to
return to the offline catalog.

## Motion

Select a layer, then Layer animation. Slide moves horizontally, Float moves
vertically, and Bounce follows a vertical arc. Signed travel is measured from
the layer's original position; a negative offset moves left or up. A cycle
includes the return trip. Up to eight clock layers can use motion, each with
1–100 px of travel and a period of 0.8–30 seconds. The preview and firmware
sample motion at approximately 10 Hz. Loading screens remain static.

## Animated GIFs

In the clock editor, choose **Edit → Import image / GIF**. The browser
composites local GIF frames (including transparency and disposal) and packs
them into one project-local PNG atlas. A GIF may contain 2–256 frames, up
to 4 MiB compressed and 24 megapixels across its frame rectangles, with a
logical size of up to 2048 × 2048. The editor scales and samples the loop
to at most 32 frames, 10 fps and 120,000 atlas pixels. Frame delays are
limited to 0.1–10 seconds. For best results use a small looping icon.
Two animated images can run per face. Move the layer as usual; its size is
fixed to the packed frame dimensions. Save As and ZIP export include the
atlas; the original GIF stays in the browser.
