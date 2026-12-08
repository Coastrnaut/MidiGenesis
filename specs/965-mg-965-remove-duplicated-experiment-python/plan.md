# Implementation Plan: Remove the duplicated experiment Python and add the script-size check (MG-965)

**Branch**: `feat/mg-960-965-equivalence-removal` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

After the migration waves (MG-930..949), the ports (MG-913, MG-914, MG-917, MG-924..928), the stats re-binding
(MG-905) and the slim wrappers (MG-963, MG-964) have landed with passing equivalence rows, this feature deletes the
Python they replaced: smf.py (149 lines), the moved sections of validity.py (3,846 lines) and freeze.py (378), and the duplicated helper copies in eNN/analysis.py. stats.py stays unchanged as the parity oracle
and leaves the run path. New `governance.r7_experiment_scripts` (cmake -P) enforces the 50-120 line range, the import
rules and the generated-client rule; `governance.r7_thin_wrappers` (MG-961) switches from report to enforce.

## Technical Context

**Language/Version**: Python 3.12 (the remaining scripts); CMake 3.28 script mode for the check.
**Primary Dependencies**: `studio smf` (MG-917), `studio corpus` (MG-913), `mg_evidence freeze` (MG-914), `studio theory
fixtures` (MG-924..926), `studio validity critique-set` (MG-927), `studio validity paraphrase-audit|plan-fields`
(MG-928), `studio stats` and validated_methods.json re-binding (MG-905), the MG-909 helpers, MG-961's check, MG-962's
report, the per-entry equivalence logs of MG-930..949.
**Storage**: none new.
**Testing**: `governance.r7_experiment_scripts` (new), `governance.r7_thin_wrappers` (enforce), `governance.r6_stats_parity`,
every `research.r7_equiv_*` and `research.r6_e*`, theory_reference's own test.
**Target Platform**: Windows x64 (record); Linux x64 dev.
**Project Type**: deletion plus governance check.
**Performance Goals**: check under 5 s.
**Constraints**: FR-011 protected files byte-identical; theory_reference/ and citations.py untouched; stats.py unchanged;
no network; dev, synthetic and planted inputs only.
**Scale/Scope**: about 5,000 lines of Python removed; 42 analysis.py files checked; about 40 importer files.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: CMake script only |
| II Offline, deterministic | pass: file-bytes-only check |
| III Modular, safe integrations | pass: logic lives in Qt-free mg_core / mg_evidence |
| IV Verified MIDI correctness | pass: smf.py removed only after `studio smf` equivalence |
| V Test-first, evidence | pass: planted copies for both checks |
| VI Honest quality | pass: unproven sections stay as named exemptions |
| VII Provenance, license | pass: registration and pinned files untouched |

Post-design re-check: pass.

## Deletion map (each row removed only with its proof)

| module / section | replaced by | owner | kept |
|---|---|---|---|
| smf.py (read, notes, maps, first_difference, writer) | `studio smf dump|diff|write` | MG-917 | nothing |
| validity.py theory fixtures, version 2, check/manifest/definitions | `studio theory fixtures generate|check|write-manifest|check-definitions` | MG-924..926 | thin `main` forwarding the same command names |
| validity.py critique set | `studio validity critique-set` | MG-927 | thin forward |
| validity.py MG-713 paraphrases, MG-716 helpers | `studio validity paraphrase-audit|plan-fields` | MG-928 | thin forward |
| freeze.py parser, check, write, registry | `mg_evidence freeze check|write` | MG-914 | RUNNER_VERSION, CONFIGURATIONS, EXPERIMENTS, RULES, thin `main` |
| corpus.py census, read, taxonomy | callers moved to `studio corpus census|read|taxonomy` | MG-913 | the whole file byte-identical (E48 pin; named exemption) |
| `clean` copies (e02, e43, e44, e47, e51, e52) | runner helper | MG-909 | none |
| `mde_at` copies (e02, e03, e43) | `studio stats` power | MG-903/909 | none |
| `one_sided` copies (e02, e43) | `one_sided_of` helper | MG-909 | none |
| `write` copies (e02, e43, e48, e63) | `write(ctx, ...)` helper | MG-909 | none |
| `realise` (e01, e03, e17, e44, e58, e59, e63, e65) | shared command flag | per-entry wave | each until its log shows identical output |

## Importers (FR-010)

| importer | names | disposition |
|---|---|---|
| tests/r6/e02, e59, e64 test files | smf | converted to `studio smf` or oracle export |
| tests/r6/e41, e43, e44 test files | validity (by path) | converted or oracle export |
| tests/r6/corpus/test_corpus_census.py, test_corpus_loader.py, tests/r6/mgl/taxonomy/fixture.py, tests/r6/e13/test_e13_loader_parity.py, tests/r6/e56, e57, e63 test files | corpus census/read/taxonomy | converted to `studio corpus` where the test checks the port; tests of corpus.py itself unchanged |
| tests/r6/corpus/critique_stored/* | corpus `load` | unchanged (corpus.py kept) |
| tests importing freeze (runner, stats, paper, pipeline, eNN tests) | constants, `load`, `check` | constants unchanged; `check`/`write` users converted to `mg_evidence freeze` or oracle export |
| scripts/experiments/eNN/analysis.py | smf, stats, validity, corpus, local helpers | already rewritten by the waves; remaining uses are exemptions |

## Project Structure

```text
scripts/experiments/smf.py                                  # deleted
scripts/experiments/validity.py, freeze.py                  # moved sections deleted, thin calls kept
scripts/experiments/corpus.py                               # unchanged (E48 pin)
scripts/experiments/eNN/analysis.py                         # duplicated helpers removed
scripts/experiments/README.md                               # layout section rewritten
tests/governance/r7/experiment_scripts_test.cmake           # new check
tests/governance/r7/experiment_scripts_exemptions.txt       # file|name or *|reason|owner
tests/governance/r7/experiment_scripts/planted_long.py.txt, planted_imports_stats.py.txt, planted_mde_at.py.txt
tests/governance/r7/thin_wrappers_test.cmake                # MODE default switched to enforce
tests/governance/CMakeLists.txt                             # registration
docs/lab/engineering/rounds/round7/equivalence/removal.md   # condition 10/5 lists, deletion proofs
```

**Structure Decision**: exemptions in a data file beside the check, like MG-961's retained list.

## Complexity Tracking

None.
