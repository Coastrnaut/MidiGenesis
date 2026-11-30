# Data model: quality gate report (`docs/release/quality-gate.json`)

Schema `midigenesis.quality_gate`, `version` 1.

| Field | Type | Rule |
|---|---|---|
| `schema`, `version` | string, int | fixed |
| `base_revision` | string | git HEAD when the run was recorded (working tree may contain the commit's changes) |
| `test_run` | TestRun | recorded Release run |
| `probe` | object | `role_profiles`, `metrics` (ints) |
| `criteria` | list of Criterion | ids T01..T11, each exactly once |
| `owner_criteria` | list of OwnerCriterion | ids H1, H2, O1..O4, each exactly once |
| `technical_gate` | string | `pass` iff every criterion `pass`, else `fail` |
| `release_status` | string | `research preview` (automation never sets anything else) |
| `good_music_claim` | string | `not permitted` while any owner criterion is not accepted |
| `minimum_human_evidence` | object | listening and usability minimums (spec clarifications) |
| `limitations` | list of string | non-empty; includes open backlog item ids |

TestRun: `config`, `total`, `passed`, `failed` (names), `not_run` (names with reason), `tests` (sorted names).

Criterion: `id`, `title`, `kind` = `automatic`, `status` in {`pass`, `fail`}, `evidence` (test names and/or
files), `detail` (string), `static` (bool: recomputed by check).

OwnerCriterion: `id`, `title`, `kind` = `owner`, `status` in {`blocked`, `owner review`}, `waits_for`,
`evidence_file`, `unblock`.
