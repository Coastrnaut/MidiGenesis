# Tasks: Reference theory checkers follow-up (MG-875)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/reference-cli-v2.md, quickstart.md
**Tests**: requested (test-first). R = scripts/experiments/theory_reference/theory_reference.py, T = scripts/experiments/theory_reference/test_theory_reference.py,
P = docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md.

## Phase 1: Setup

- [X] T001 Capture the version 1 baseline: run R `check` (no options) on all 415 tests/r6/theory/fixtures/dev/*.notes.json at the pre-change revision and store the sha256 of each output in .autonomy/evidence/MG-875/v1-baseline.txt (command, exit codes, revision)

## Phase 2: Foundational

- [X] T002 Add `--definitions 1|2` (default 1) and `--performed` (version 2 only, else exit 2) to the `check` command and a `version` parameter to `check()` in scripts/experiments/theory_reference/theory_reference.py; version 1 returns exactly the old object (no new keys)

## Phase 3: User Story 1 - Independence scan closes the `..` escape (P1)

**Independent test**: `python -I T frozen` reports the planted escape.

- [X] T003 [US1] Test first: plant `scripts/experiments/theory_reference/../corpus.py` in a temporary copy in `frozen()` of scripts/experiments/theory_reference/test_theory_reference.py and expect a problem naming the escaping path; run `frozen` and see it fail
- [X] T004 [US1] Add the `..` refusal (prefix followed by a path with a `..` segment) to `scan_problems` in scripts/experiments/theory_reference/test_theory_reference.py; existing planted cases keep passing

## Phase 4: User Story 2 - Reference version 2 (P1)

**Independent test**: `selftest` and `dev` with the version 2 cases and passages.

- [X] T005 [US2] Test first: add version 2 selftest cases typed from theory-definitions-v2.md to scripts/experiments/theory_reference/test_theory_reference.py: V5 (held leading tone into I, prepared seventh resolved/unresolved), V6 (crossed whole note and re-struck quarters equal with persistence_ticks 1920; one quarter at one onset is a finding only when it lasts a beat), V7 (sep/1 split of overlapping notes with separation "sep/1"; info severity on M and on the (M, C1) pair), V8 (retardation, suspension, appoggiatura through one non-chord tone, passing away), V11 (similar finding, contrary none), V13 (snap within 30 ticks, bridge under 120, off-grid diagnostic), and the result fields of version 2 (definitions_version 2, v2 sha256); keep the version 1 cases under version 1
- [X] T006 [US2] Test first: extend `dev()` in scripts/experiments/theory_reference/test_theory_reference.py to score tests/r6/theory/fixtures-v2/dev (158 passages, manifest `mg.theory.fixture_manifest/2`) with version 2 per contracts/reference-cli-v2.md (family for worked examples, scored_rules for new passages, expected/expected_absent otherwise, not-applicable dict for every rule passage) next to the 415 version 1 passages; per-version KNOWN_LABEL_DEFECTS and KNOWN_FIXTURE_NOTES
- [X] T007 [US2] Implement V5 + V8 tendency tones (RD-V2-1..4) in scripts/experiments/theory_reference/theory_reference.py
- [X] T008 [US2] Implement V6 crossing persistence (RD-V2-5) and the evidence `persistence_ticks` in scripts/experiments/theory_reference/theory_reference.py
- [X] T009 [US2] Implement V7 sep/1 and pop severities (RD-V2-6) in scripts/experiments/theory_reference/theory_reference.py; version 2 load accepts overlapping notes in a voice
- [X] T010 [US2] Implement V11 `vl.dim_to_perfect_fifth` (RD-V2-8) in scripts/experiments/theory_reference/theory_reference.py and allow the rule id in the schema check of scripts/experiments/theory_reference/test_theory_reference.py
- [X] T011 [US2] Implement V13 pre/1 under `--performed` (RD-V2-7) in scripts/experiments/theory_reference/theory_reference.py
- [X] T012 [US2] Run `selftest` and `dev`; adjudicate every version 2 mismatch against the definitions text (fix the reference when the text says so; otherwise KNOWN_LABEL_DEFECTS[2] with the quoted sentence) until 0 unadjudicated mismatches
- [X] T013 [US2] Compare the 415 version 1 outputs with T001's baseline (byte-identical) and log to .autonomy/evidence/MG-875/v1-identity.txt

## Phase 5: User Story 3 - Fixture notes and dispositions (P2)

- [X] T014 [P] [US3] Per-version fixture notes in scripts/experiments/theory_reference/test_theory_reference.py: version 2 drops we-10c bass_pc and the hn.cadence_* double listing (MG-874 C3, C2); version 1 keeps them marked "fixed in version 2"
- [X] T015 [P] [US3] Write specs/875-mg-875-reference-theory-checkers-follow-up-mg-728-red/mg728-dispositions-check.md: every row of MG-728's redteam-dispositions.md (read only; that spec is frozen at its gate) with its disposition and whether it was deferred to MG-875; fixed/rejected for each deferred row

## Phase 6: User Story 4 - Protocol and frozen set (P2)

- [X] T016 [US4] Add section 12 "Reference version 2 (MG-875)" to P: versions (v1 set a317540b..., v2 set), change-log rows (quoted sentence, rule, files, reason), RD-V2-1..8, version 2 dev counts, adjudication rows, opened-file list, no product source opened; update the status line and section 8 for per-version notes
- [X] T017 [US4] Run `python -I T hashes` after the last change of R and T and replace the Frozen hashes block of P; run `frozen`

## Phase 7: Polish and evidence

- [X] T018 Test-count check: `selftest` prints worked examples 31, version 2 cases >= 14, input defects 17; `dev` prints passages v1 415, v2 158; `frozen` prints frozen files 2
- [X] T019 Evidence: run selftest, dev, frozen on the final revision, logs in .autonomy/evidence/MG-875/, and .autonomy/evidence/MG-875/evidence.md listing command, exit code, log sha256, revision
- [X] T020 Scan the changed files for user home paths, attribution lines and the forbidden word list; `git status` clean

## Dependencies

T001 -> T002 -> (US1: T003 -> T004) and (US2: T005, T006 -> T007..T011 -> T012 -> T013) -> US3 (T014, T015 in parallel)
-> US4 (T016 -> T017, last change of R and T) -> T018 -> T019 -> T020.

## Parallel examples

T014 and T015 touch different files. T003/T004 (scan) and T007-T011 (rules) are in different files but T017 must
follow all of them.

## Implementation strategy

MVP: US1 (the scan fix). Then US2 (version 2), US3, US4 (re-pin last).
