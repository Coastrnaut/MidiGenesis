# Contract: export_report.json (schema midigenesis.export_report, version 1)

Written into every package exported by `midigenesis export` and the studio bundle export, listed in
`manifest.json` `files` with its sha256.

```json
{
 "counts": {"chord_duration": 2, "same_pitch_overlap": 2},
 "items": [
  {"detail": "...", "disposition": "fixed", "kind": "same_pitch_overlap", "pitch": 62, "target": "full_composition.mid",
   "tick": 960, "track": 0, "trackName": "piano"}
 ],
 "musicxmlStructure": {"checked": true, "issues": []},
 "schema": "midigenesis.export_report",
 "total": 4,
 "version": 1
}
```

Kinds: `tempo_change`, `key_change`, `chord_duration`, `duplicate_pitch`, `same_pitch_overlap`, `overlap_truncated`,
`percussion_track`, `microtiming`, `controllers`, `velocities`, `legato`.

Dispositions: `dropped` (the detail is absent from the file), `changed` (written differently), `fixed` (the file was
corrected on purpose: same-pitch overlaps in MIDI).

## CLI output contract (`midigenesis export`)

After the existing `bundle`, `musicxml_not_exported:` and `midi_rewritten:` lines:

```text
export_report: <bundle dir>/export_report.json items=<total>
export_drop: <kind>=<count>        (one line per kind present, sorted by kind)
```

Exit codes unchanged (0 ok; existing failure codes); no new code.
