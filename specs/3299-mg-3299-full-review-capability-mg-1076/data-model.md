# Data model: MG-3299

- `SeedVariance` (AC-7): existing fields unchanged; new `errors` (one optional error per seed, seed order) and `failed` (count). JSON: a failed row `{seed, error:{code, message}}`; `failed` only when not zero.
- `TrackStyle` (AC-4): unchanged fields; the pattern comes from the same-colour order of the song's tracks.
- Record take quantize (AC-5): new `ends` flag, default off; not stored (a preview option).
- Panel sizes (AC-2): kept with the window layout like other dock sizes; no new stored data.
