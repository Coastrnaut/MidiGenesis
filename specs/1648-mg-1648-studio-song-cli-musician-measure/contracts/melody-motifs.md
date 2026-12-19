# Contract: `studio melody motifs`

```text
midigenesis_studio_core studio melody motifs (--project DIR [--branch B] | --input SONG.mid) [--track N] [--json]
```

Output (`--json`):

```json
{"schema": "mg.studio.melody_motifs/1", "figure_notes": {"min": 4, "max": 8}, "ostinato_min_run": 3,
 "tracks": [0, 2], "motifs": [{"track": 0, "notes": 5, "pitches": [...], "tagged": false,
 "places": [{"start": 0, "position": "1.1.0", "end": 1920, "note_ids": [...], "tagged": false}, ...]}],
 "ostinatos": [{"track": 0, "notes": 4, "pitches": [...], "run": 6, "start": 3840, "position": "3.1.0", "end": 15360,
 "tagged": false}], "outcome": "found" | "none", "note": "literal repeats only; a description, not a judgement"}
```

Exit codes: 0 found or none; 2 `studio.usage.track` (missing or unpitched track) or `studio.usage.params` (unknown
parameter). Side effect: read. No provider, no network.
