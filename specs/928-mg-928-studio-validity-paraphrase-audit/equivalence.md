# Equivalence evidence: MG-928 paraphrase audit, plan fields and `theory key --batch`

Old: `scripts/experiments/validity.py` (`number_words`, `mentions`, `audit_paraphrase`, `brief_text`,
`para_target_problems`, `para_files`/`para_set_problems` hash rule; `key_parts`, `section_name`, `plan_fields`,
`target_fields`, `same`, `compare`) and the E52 acceptable-key rule (`correct` in scripts/experiments/e52/analysis.py).
New: `mg::analysis::paraphrase` (src/analysis/paraphrase_audit.cpp), `mg::analysis::planfields`
(src/analysis/plan_fields.cpp), `studio validity paraphrase-audit`, `studio validity plan-fields` and
`studio theory key --batch` (src/cli/studio_validity_sets.cpp, src/cli/studio_theory.cpp). The reference key finder
stays in theory_reference/ and is neither linked nor called (I2). Comparison is mechanical and run by CTest; no
estimate, interval or outcome is computed. Input classes follow docs/lab/paper/v2/equivalence-checklist.md 1.3.

## Inputs

| Class | Input | Why it is allowed |
|---|---|---|
| D/I | the frozen MG-713 paraphrase set `tests/r6/metamorphic/briefs` (240 paraphrases, manifest set sha256) with the main-set briefs and target sidecars | audit records (parse and mention problems, file hashes) are intermediate artifacts, not outcomes |
| D | plan MGL fixtures `tests/r7/validity_sets/fixtures/mg928/plan_a..d.mgl`, `probe.mgl` | written for this test |
| D | key passages of the theory dev split `tests/r6/theory/fixtures/dev` (never the test split) | the dev split named in E52 |
| P | a paraphrase copy with a changed tempo (its file hash no longer the manifest's); hand-written audit cases (number words, mentions, missing and contradicting targets) | planted on D |

Goldens: `tests/r7/validity_sets/fixtures/mg928/goldens.json`, written by the Python functions above on these inputs
(`python -I`, a scratch generator importing validity.py and e52): 6 audit cases, 26 mention cases, 8 number-word
cases, 5 plan field blocks, 5 plan pairs, 7 key-part cases, 4 section names, 7 acceptable-hit cases.

## Results (old vs new)

| Case | Class | Old (Python) | New (C++) | Verdict | Test |
|---|---|---|---|---|---|
| audit of the committed paraphrase set: rows | D/I | 240 rows, 0 problems | 240 rows, 0 problems, outcome clean | identical | core.r7_paraphrase_audit, cli.r7_paraphrase_audit |
| set sha256 over the listed files | D/I | the manifest's set_sha256 | same value, set_matches true | identical | core.r7_paraphrase_audit, cli.r7_paraphrase_audit |
| number words, mentions, audit cases (goldens) | D/P | goldens | equal per case | identical | core.r7_paraphrase_audit |
| planted file hash (a changed listed file) | P | "manifest hash of main-01.json does not match" | same text, set_matches false | identical | core.r7_paraphrase_audit |
| missing listed file | P | "missing README.md" first of 2 problems | same | identical | core.r7_paraphrase_audit |
| planted paraphrase with a changed tempo | P | problems (target and manifest hash) | outcome problems | identical outcome | cli.r7_paraphrase_audit |
| plan fields of 5 plans | D | goldens | equal per field | identical | core.r7_plan_fields |
| pair verdicts (same/flip) and target checks, 5 pairs | D | goldens | equal per field | identical | core.r7_plan_fields, cli.r7_paraphrase_audit |
| key_parts, section_name, acceptable hits | D | goldens | equal per case | identical | core.r7_plan_fields |
| batch rows vs one-by-one `theory key` calls on dev passages | D | single-call key, tied, tied keys | equal per row | identical | core.r7_key_batch, cli.r7_key_batch |
| batch acceptable_hit vs the ported e52 `correct` (itself equal to the Python on the 7 golden hit cases) | D | rule on the single-call key | equal per row | identical | core.r7_key_batch, core.r7_plan_fields |
| `--estimator as` | - | arm not run (deviation-log row 33) | refused with key.unknown_option, exit 2, before any input is read | as registered | core.r7_key_batch, cli.r7_key_batch |

Failure paths: a missing paraphrase folder or plan file exits 3, missing parameters exit 2, a plan that does not parse
exits 4, a missing batch input is an error row while the batch continues (exit 0); `theory key` without `--batch` and
without a song is still studio.usage.song.

## Proposed path-map rows (research-owned file docs/lab/round6/experiments-path-map.md)

| Old | New | Evidence |
|---|---|---|
| `scripts/experiments/validity.py` number_words, mentions, audit_paraphrase, brief_text, para_target_problems, para_set_problems (hash rule) | `studio validity paraphrase-audit` | MG-928; core.r7_paraphrase_audit, cli.r7_paraphrase_audit |
| `scripts/experiments/validity.py` key_parts, section_name, plan_fields, target_fields, same, compare | `studio validity plan-fields` | MG-928; core.r7_plan_fields, cli.r7_paraphrase_audit |
| `scripts/experiments/e52/analysis.py` per-passage key calls and `correct` | `studio theory key --batch --estimator kk|temperley` | MG-928; core.r7_key_batch, cli.r7_key_batch |
