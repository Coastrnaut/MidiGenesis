# Data model: MG-3483

## Renderer entry (`manifest.json` → `audio.renderer`, present only with a SoundFont)

| field | type | rule |
|---|---|---|
| name | string | the name recorded with the render (`SynthBackend::nameFor`), equal to the MG-3522 record's `renderer` |
| version | string | renderer version text cut at 64 bytes, or `unknown` |
| soundfont.name | string | SoundFont file name only, equal to the record's `soundfont.name` |
| soundfont.sha256 | string | 64 lower-case hex, equal to the record's `soundfont.sha256` |
| soundfont.version | string | `<major>.<minor, two digits>` from `ifil`, or `unknown` |

JSON keys are written sorted (the Json dump order), indent 1, as the rest of the manifest.

## SoundFontUse (core struct)
name, sha256, licence (MG-3522), version (new, default `unknown`; not written into the record).
