# Contract: SoundFont record (MG-3522)

File: `<sound file name>.soundfont.json` in the sound file's folder (bundle: `preview.wav.soundfont.json`, listed in
`manifest.json` files). UTF-8 JSON, keys in fixed (sorted) order, indent 1, final newline, no time stamp, no path.

```json
{
 "renderer": "fluidsynth-2.4.0/gm.sf2#ffffffffffff",
 "schema": "midigenesis.soundfont_record/1",
 "sound_file": {"bytes": 1234, "name": "song.wav", "sha256": "<64 hex of the sound file>"},
 "soundfont": {"licence": "CC-BY 3.0", "licence_known": true, "licence_truncated": false, "name": "gm.sf2", "sha256": "<64 hex>"}
}
```

Unknown licence: `"licence": "unknown", "licence_known": false`. Licence text longer than 65536 bytes is cut there
(at a UTF-8 character boundary) with `licence_truncated: true`.

Check (core): record text + sound bytes ->
- ok when sound_file.sha256 and bytes equal the sound's;
- `soundfont_record.mismatch`: "the record names sound <expected sha> (<n> bytes) but the file is <found sha> (<m> bytes)";
- `soundfont_record.invalid`: not JSON, other schema, or missing/ill-formed sound_file fields.

Write failure: `soundfont_record.io` (the render reports it; the sound file stays).
