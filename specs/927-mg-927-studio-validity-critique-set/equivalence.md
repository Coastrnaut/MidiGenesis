# Equivalence evidence: MG-927 `studio validity critique-set write|check`

Old: `scripts/experiments/validity.py` (`crit_generate`, `crit_one`, `crit_readme`, `crit_outputs`,
`crit_statement_problems`, `crit_check`, `crit_self_test`). New: `mg::analysis::critiqueset`
(src/analysis/critique_set.cpp) behind `studio validity critique-set write|check` (src/cli/studio_validity_sets.cpp).
Comparison is mechanical (byte equality, or the exact Python problem wording) and run by CTest; no estimate, interval or
outcome is computed. Input classes follow docs/lab/paper/v2/equivalence-checklist.md section 1.3.

## Inputs

| Class | Input | Why it is allowed |
|---|---|---|
| D | `tests/r6/critique/validation_set/facts.json`, `scripts/experiments/critique_templates.json` and the committed set they generated (statements.jsonl, README.md, manifest.json, set sha256 `27c515a9c6a251f7b1afb280f46046471b100e5bcfa129cc631a7e4cc7fbc388`) | the MG-701 validation set is a development fixture, not a registered input |
| P | the nine planted data defects of `crit_self_test` applied to copies of the committed set, plus a missing README | planted on D |

Never used: registered evaluation inputs, out/r6-holdout, its backup, the sealed briefs.

## Results (old vs new)

| Case | Class | Old (Python) | New (C++) | Verdict | Test |
|---|---|---|---|---|---|
| statements.jsonl regenerated from facts + templates | D | committed bytes (written by crit_generate) | same bytes | identical | core.r7_critique_set, cli.r7_critique_set |
| README.md regenerated | D | committed bytes | same bytes | identical | core.r7_critique_set, cli.r7_critique_set |
| manifest.json regenerated (file hashes, counts, set sha256) | D | committed bytes | same bytes | identical | core.r7_critique_set, cli.r7_critique_set |
| statement count | D | 600 | 600 | identical | core.r7_critique_set |
| check of the committed set | D | 0 problems | 0 problems, outcome matches | identical | core.r7_critique_set_check, cli.r7_critique_set |
| changed label | P | "disagrees with its construction class" | same wording | identical | core.r7_critique_set_check |
| edited text | P | "differs from a fresh regeneration" | same wording | identical | core.r7_critique_set_check, cli.r7_critique_set |
| removed statement | P | "statement count" | same wording | identical | core.r7_critique_set_check |
| altered number inside its precision | P | "within reach" | same wording | identical | core.r7_critique_set_check |
| wrong_bar at the true section | P | "names the true" | same wording | identical | core.r7_critique_set_check |
| wrong_direction equal to the fact | P | "states the measured direction" | same wording | identical | core.r7_critique_set_check |
| invented name that is a registry id | P | "is a registry id" | same wording | identical | core.r7_critique_set_check |
| one form family in a class | P | "surface-form families" | same wording | identical | core.r7_critique_set_check |
| changed listed file | P | "does not match its sha256" | same wording | identical | core.r7_critique_set_check |
| missing README | P | "manifest: ... does not match its sha256" | same wording | identical | core.r7_critique_set_check |

Failure paths: facts that are not JSON give `critique_set.parse` (exit 4), an empty direction pool gives
`critique_set.generate` (exit 5), an existing output without `--overwrite` exits 7 (cli.r7_critique_set).

## Independence (I3)

`governance.r7_generator_independence` follows the include closure of the generator sources (critique_set.cpp/.h and
py_json.cpp/.h) and fails on any critique checker, fault, matcher, splitter or orchestration header or symbol; its
self-tests plant a header and a symbol dependency and both are reported. `crit_check`'s AST import scan and git freeze
order are replaced by this check.

## Proposed path-map rows (research-owned file docs/lab/round6/experiments-path-map.md)

| Old | New | Evidence |
|---|---|---|
| `scripts/experiments/validity.py` crit_generate, crit_one, crit_readme, crit_outputs | `studio validity critique-set write` | MG-927; core.r7_critique_set, cli.r7_critique_set |
| `scripts/experiments/validity.py` crit_statement_problems, crit_check, crit_self_test | `studio validity critique-set check` | MG-927; core.r7_critique_set_check, cli.r7_critique_set, governance.r7_generator_independence |
