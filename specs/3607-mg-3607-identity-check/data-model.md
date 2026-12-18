# Data model: MG-3607

## Anchors file `mg.chart.identity-anchors/1` (input)

| Key | Type | Rule |
|---|---|---|
| `schema` | string | must be `mg.chart.identity-anchors/1` |
| `dialect` | `funk` or `industrial` | needed for chart text without `--dialect`; must agree with `--dialect` |
| `required` | list of check names | default: the two blocking checks; a non-blocking name is reported, never decides; an unknown name gives `unknown` |
| `lead` | lane | needed by `backing_repitch` |
| `backing_repitch`, `onset_nudge` | bool | decisions 111 and 114 (reported) |
| `harmony` | `{scale: [pc], chords: [{name, start, end, tones}]}` | pitch classes 0-11, half-open spans |
| `riffs` | `[{id, lane, occurrences: [{start, end}]}]` | decision 127 (reported) |
| `phrases` | `[{id, lane, start, end, fields, link, role, doubles, anchors}]` | id unique; span `[start, end)`; `role` hook, answer, quote or doubling |
| anchor | `{kind, lane, tick, pitch, with_lane, with_tick}` | kinds motif_head, entry, exit, unison, kick_bass, handoff |

Unknown keys, malformed values or a duplicate phrase id: refusal `chart.identity.anchors`, exit 4, nothing judged.

## Checks (eight, report order)

`attacks`, `denominators` (blocking under decision 128); `timing`, `anchors`, `outside`, `controls`, `conductor`,
`harmony` (report-only). Each has status `pass`, `fail` or `unknown`.

## Report `mg.chart.identity/1` (output, rules `mgchart-identity/2`)

| Key | Content |
|---|---|
| `schema`, `rules` | `mg.chart.identity/1`, `mgchart-identity/2` |
| `parent`, `candidate` | SHA-256 of the inputs (no paths) and counts |
| `status` | `fail` if a required blocking check fails, else `unknown` if one is unknown, else `pass` |
| `first_failure` | check, lane, phrase, tick, kind, before, after of the earliest blocking failure; `{}` when nothing blocks |
| `report_only` | `{failures, first}` for the non-blocking checks |
| `checks` | per check: name, required, blocks, status |
| `denominators` | metric ids and counts of both sides, lost and gained ids |
| `lanes`, `phrases`, `links`, `riffs`, `timing` | per-lane and per-phrase proofs, link groups (worst member status, `same_edit`), riff and nudge findings |
| `unknown` | the reasons for every `unknown` |
| `text` | the text summary the CLI prints without `--json` |

State: the report is computed once per input pair; nothing is stored.
