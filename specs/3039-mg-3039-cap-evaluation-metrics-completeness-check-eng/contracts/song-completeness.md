# Contract: `studio song completeness` (MG-3039)

Read-only. Options: `--branch NAME` (with `--project`), `--input`, `--json`.

```json
{"schema": "mg.studio.song_completeness/1", "outcome": "complete|gaps|no_plan", "plan": "attached|detached|none",
 "sections": [{"name": "Verse", "start_bar": 1, "bars": 8, "present": true}],
 "places": [{"part": "Bass", "role": "bass", "section": "Verse", "section_index": 0, "state": "sounding|gap|planned_rest", "reason": "", "notes": 32}],
 "counts": {"sounding": 5, "gaps": 1, "planned_rests": 0}, "extra_parts": ["Pad 2"], "note": "..."}
```

Exit 0 for every outcome (it is a report). `reason` is empty unless `state` is `gap`. `plan` is `detached` when the plan is kept for reference only.

`Status analysis::verifyCompleteness(report, plan, song)`: `completeness.places` (a line is missing or extra), `completeness.state`,
`completeness.reason`, `completeness.count`, `completeness.outcome`; the message names the part and the section. The command answers
`studio.report.false` when its own report fails (exit 5; it never prints it).
