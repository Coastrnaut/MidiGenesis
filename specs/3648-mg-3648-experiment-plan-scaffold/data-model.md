# Data model: Experiment plan scaffold

## Edit item (one per changed note)
| Field | Type | Meaning |
|---|---|---|
| lane | string | lane code (for example BASS, CLAV) as chart-extract reports it |
| section | int >= 1 | section number in the chart (1-based, order of `SECTION` lines) |
| index | int >= 1 | 1-based position of the note in `chart-extract --lane L --section S --boundary-policy preserve` |
| pitch | int 0..127 | new MIDI key (only when changed) |
| start | int >= 0 | new onset in ticks from the section start (only when changed) |
| duration | int >= 1 | new length in ticks (only when changed) |
| velocity | int 1..127 | new velocity (only when changed) |

Validation: at least one of pitch, start, duration, velocity; items sorted by (section, lane, index); at most 4096.

## Scaffolded plan (mg.experiment/1)
- `schema`, `question`, `budget {workers: 1, seconds: 300}`
- `reference`: `source {path, sha256}`, `midi {path, sha256}` (paths relative to the plan folder), `weights`, `dialect`,
  `lead`, `lead_section`, `lane`, `section`, `kit`, `mix`, `plan: {}`
- `choices`: one `{id, bundle: [edit items]}`
- `$fields`: field name → description (documentation only; ignored by the runner)

## Scaffold report (stdout JSON)
`schema "mg.experiment.scaffold/1"`, `plan` (path), `plan_sha256`, `edits`, `changed` ([{lane, section, notes}]),
`step_sha256`, `parent_sha256`, `reproduced` (true/false/null), `candidate_sha256`, `stop` (runner stop reason when
verified), `verified` (false with --no-verify).

## States
written → verified (reproduced true) | not reproduced (false, exit 3) | unverified (null: runner stopped, exit 3) |
skipped (--no-verify, exit 0). A refusal writes nothing (exit 2).
