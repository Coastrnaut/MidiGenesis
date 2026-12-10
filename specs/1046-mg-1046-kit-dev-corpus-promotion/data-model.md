# Data model: MG-1046

## Corpus `mg.kit.corpus/1`
`id`, `version` (integer >= 1), `purpose` (`dev`), `briefs[{id, text, params {key, mode, metre, tempo, sections
[{name, bars}], roles[]}}]` (1-500, ids unique), `splits {dev[], withheld[]}` (disjoint, covering all ids), `sha256`.

## Change record `mg.kit.corpus_change/1`
`id`, `old_version`, `new_version`, `added[{id, sha256}]`, `removed[...]`, `edited[{id, old_sha256, new_sha256}]`.

## Regression report `mg.kit.regress/1`
`corpus {id, version}`, `seeds[]`, `diagnostics[{name, unit, base {arms[], artifacts_read}, candidate {arms[],
artifacts_read}}]`; `unit` is `note` (boundary_crossing), `onset` (offgrid_at_boundary) or `artifact` (import_failed);
each arm entry is `{arm, count, attempts, attempts_affected, briefs[{brief_id, count}]}` (arms never pooled; research
rulings 2026-12-10 section 21, a5 item 6b). No preference or quality field.

## Promotion record `mg.kit.promotion/1`
`subject {kind, id, version}`, `base {id, version}`, `use_case[]`, `corpus {id, version, sha256}`,
`comparisons[{definition_id, definition_sha256, attempt_ids[]}]`, `evidence_level`, `evidence` (`packet_key_sha256`,
`pairs_judged` for owner_listening; `registration_id` for study), `decision`, `limits`, `next_hypothesis`, `date`
(ISO date), `reviewer` (1-100 chars), `supersedes?`, `callers[]` and `callers_checked` (only for `retire_candidate`). Closed schema.

| Evidence level | Required | Use case limit |
|---|---|---|
| technical | comparisons | roles in the comparison only |
| owner_listening | packet key sha256, pairs_judged >= 1 | roles judged |
| study | registration id | as registered |

## Grouped report `mg.kit.report/1`
`groups[{corpus {id, version}, denominator, rows[...]}]`.
