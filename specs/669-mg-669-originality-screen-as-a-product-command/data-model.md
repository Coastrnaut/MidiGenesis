# Data model: MG-669

- ScreenLine {track: string, melody: notes}: top line of one pitched track.
- ScreenSource {label: 1..128 bytes, unique; provenance: `original` | `approved:<note>`; identity: optional {file, sha256};
  lines: ScreenLine[]}.
- Screen report `midigenesis.originality_screen/1`: see contracts/screen.md.
- References manifest `midigenesis.screen_references/1`: {schema, sources: [{label, provenance, file}] (1..64)}.
- Outcome: `hit` (max_overlap >= threshold) | `clear` | `not_screened` (no sources).
