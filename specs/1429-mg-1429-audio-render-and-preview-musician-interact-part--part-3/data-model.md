# Data Model: MG-1429

## SoundFontSpelling

| Field | Meaning |
|-------|---------|
| label | `as given`, `short path` or `system code page` (used in the backend reason) |
| bytes | the path bytes handed to the synthesizer library |

Rules: the first entry is always the UTF-8 path as given; Windows-only entries exist only when lossless; no duplicate `bytes`.

## Load diagnostic (BackendResolution fields, unchanged shape)

| code | when |
|------|------|
| `fluidsynth.ok` | a spelling loaded; `reason` names a non-default spelling ("loaded through the short path") |
| `soundfont.missing` | the file does not exist (any characters) |
| `soundfont.load_failed` | every spelling refused, path all ASCII |
| `soundfont.path_encoding` | every spelling refused, path has a non-ASCII character, file valid and approved |

State flow: settings → library → SoundFont present → fingerprint → approval → spelling probe loop → backend (or oscillator with the code).
