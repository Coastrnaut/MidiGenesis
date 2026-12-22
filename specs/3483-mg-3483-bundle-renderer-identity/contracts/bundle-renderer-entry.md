# Contract: bundle renderer entry and its check (MG-3483)

## Writer
`exportProduction` with `renderAudio` and a backend whose `soundFont()` is set writes:

```json
"audio": {
 "instrumentSet": "<backend name()>",
 "renderer": {
  "name": "<nameFor(song)>",
  "soundfont": {"name": "<file>.sf2", "sha256": "<64 hex>", "version": "2.01"},
  "version": "<renderer version or unknown>"
 },
 "sampleRate": 44100,
 "seconds": 1.5
}
```
Without a SoundFont the `audio` object is unchanged (no `renderer` key).

## Check (`checkBundleFiles(folder)`, code `bundle.changed`)
When `files` lists `preview.wav.soundfont.json`:
- record unreadable or not JSON: "preview.wav.soundfont.json: it is not a SoundFont record"
- no `audio.renderer` or a field missing: "manifest.json: the preview has a SoundFont record but no complete renderer entry (export again to add it)"
- name, SoundFont name or SHA-256 differs: "manifest.json: the renderer entry names <field> <entry value> but the SoundFont record names <record value>"
Otherwise the result is as before.
