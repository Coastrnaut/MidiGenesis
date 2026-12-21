# Contract: `studio song sections` (MG-2992)

Read-only. Options: `--branch NAME` (with `--project`), `--input`, `--json`.

```json
{"schema": "mg.studio.song_sections/1", "outcome": "all_found|some_unknown|no_sections", "labels_from": "plan|song",
 "sections": [{"label": "Chorus", "planned_bar": 9, "bars": 8, "boundary": 9, "offset_bars": 0, "reason": ""},
              {"label": "Verse 2", "planned_bar": 17, "bars": 8, "boundary": "unknown", "offset_bars": null, "reason": "no_change_near"}],
 "changes": [1, 9, 25], "unnamed_changes": [25], "note": "..."}
```

Exit 0 for every outcome. `labels_from` is `plan` when the song version carries its plan.

`Status analysis::verifySectionBoundaries(report, song)`: `sections.missing`, `sections.label`, `sections.boundary` (not a change in the notes, too
far away or used twice), `sections.unknown` (no boundary and no reason, or a reason that does not hold), `sections.changes`; the message names
the section. The command answers `studio.report.false` when its own report fails.
