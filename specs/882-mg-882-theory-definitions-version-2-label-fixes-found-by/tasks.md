# Tasks: Theory definitions version 2 label fixes (MG-882)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/amendment-a1.md, quickstart.md
**Tests**: the existing CTest checks (spec SC-004) plus one planted self-test case in `theory check-v2` (FR-004).

## Phase 1: Setup

- [X] T001 Capture the pre-change sha256 of every version 1 file, the version 2 definitions and the 158 version 2 notes files into .autonomy/evidence/MG-882/before.txt (byte-identity baseline for SC-002)

## Phase 2: Foundational

- [X] T002 Write amendment A1 per contracts/amendment-a1.md in docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2-amendment-1.md (base sha256, A1.1 V6 reading, A1.2 relabel table of spec "Label fixes", research recheck request with the inner-voice question of research R3)

## Phase 3: User Story 1 and 2 - crossing and tendency-tone labels (P1)

**Independent test**: `python -I scripts/experiments/theory_reference/test_theory_reference.py dev` scores the 21 passages with no exclusion.

- [X] T003 [US1] Add `LABEL_FIXES_A1` (the six B1 crossing findings: rule, voices, tick, severity "warning", evidence {"persistence_ticks": n}) to scripts/experiments/validity.py next to `relabelled()`
- [X] T004 [US2] Add the 15 B2 passages to `LABEL_FIXES_A1` in scripts/experiments/validity.py (17 leading-tone findings with evidence {"leading_tone", "resolution"}, one seventh finding {"seventh", "resolution"}, plus "key"; severity info on the pop melody M, warning otherwise)
- [X] T005 [US1] Apply `LABEL_FIXES_A1` in `relabelled()` of scripts/experiments/validity.py: expected += constructed findings (definitions_sha256 version 2), rule removed from expected_absent, changes += "A1"
- [X] T006 [US1] Empty `KNOWN_LABEL_DEFECTS[2]` in scripts/experiments/theory_reference/test_theory_reference.py (drop V6_TEXT/V8_TEXT, comment names MG-882 and amendment A1)

## Phase 4: User Story 3 - freeze (P1)

**Independent test**: `python -I scripts/experiments/validity.py theory check-v2 --self-test` and `test_theory_reference.py frozen`.

- [X] T007 [US3] Record `amendments.A1` {path, sha256} in the manifest of `build_v2()` and add the checks "amendment missing: A1" / "amendment sha256 differs from the version 2 manifest: A1" plus a planted self-test case to `v2_problems`/`check_v2` in scripts/experiments/validity.py
- [X] T008 [US3] Regenerate tests/r6/theory/fixtures-v2 with `python -I scripts/experiments/validity.py theory write-v2`; confirm exactly 21 label files and the manifest changed (git diff --stat)
- [X] T009 [US3] Update docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md: 12.2 row R2-11 (MG-882, KNOWN_LABEL_DEFECTS[2] emptied, reference version unchanged), 12.4 dev counts (0 excluded) and B1/B2 verdict "fixed by MG-882 (amendment A1)", Frozen hashes block from `test_theory_reference.py hashes`
- [X] T010 [US3] Refresh pins with `cmake -DCLASS=pins -P cmake/goldens_update.cmake` on a clean tree (tests/fixtures/pins-manifest.json)

## Phase 5: Polish

- [X] T011 Run quickstart steps 2-4 and the anchored ctest line of SC-004; logs to .autonomy/evidence/MG-882/
- [X] T012 Compare against T001: every version 1 file, the version 2 definitions and all 158 notes files byte-identical (SC-002)
- [x] T013 Research recheck of the corrected labels, the V6 reading and the inner-voice question (FR-008): DONE by research (research/paper ea165f0f7, redteam-verification.md "MG-882 amendment A1 recheck"): A1.1 agreed; 19 of 21 labels exact; A1.3 the two seventh_held labels (-k00maj-0180, -k01min-0183) move with the reference to amendment A2 (MG-887)

## Dependencies

T001 -> T002 -> T003/T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012. T013 is outside this
agent (research). T003 and T004 edit the same table (sequential).

## Implementation strategy

One pass: all three stories ship together because the freeze needs every label corrected.
