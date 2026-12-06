# Tasks: MG-887 TD 9 step 4 inner-voice exception (amendment A2)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/amendment-a2.md. **Tests**: test-first.

## Phase 1: Setup

- [X] T001 Record the baseline: `test_theory_reference.py dev` OK with the two passages giving a vl.unresolved_leading_tone finding; sha256 of every tests/r6/theory/fixtures-v2 and fixtures file (for the byte-identity check)

## Phase 2: Foundational

- [X] T002 Write docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2-amendment-2.md (A2.1 reading quoting TD 9 step 4 and V8 item 3; A2.2 the two passages; A2.3 research recheck ea165f0f7; A2.4 held degree 5 not decided)

## Phase 3: User Story 2 - reference agrees (P1)

- [X] T003 [US2] Step-4 cases in scripts/experiments/theory_reference/test_theory_reference.py (version 2 cases): inner voice B3, G3 inside V7, G3 again at tc over I -> no finding; same in the top voice -> finding; same over vi -> finding
- [X] T004 [US2] scripts/experiments/theory_reference/theory_reference.py `check_tendency_tones_v2`: for the leading tone in an inner voice over I (i), take TD 9 step 3's r (`resolution`) and skip the finding when r.pitch = n.pitch - 4; docstring names reference version 3

## Phase 4: User Story 1 - labels (P1)

- [X] T005 [US1] scripts/experiments/validity.py: `LABEL_FIXES_A2` (the two ids), skip A1 for them and set `changes` to ["C2", "A2"]; manifest `amendments.A2`; check-v2 reports a missing or changed A2 like A1 (self-test case)
- [X] T006 [US1] Regenerate tests/r6/theory/fixtures-v2 with `validity.py theory write-v2`; only the two labels and manifest.json change

## Phase 5: Polish

- [X] T007 Protocol docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md: section 9 entry (TD 9 step 4 quoted), 12.1 row reference version 3, change-log row R3-1, 12.4 note, new frozen hashes (`test_theory_reference.py hashes`)
- [X] T008 Run governance.r6_theory_reference, _frozen, _selftest, governance.r6_theory_definitions_v2, core.r6_theory_fixtures_v2_load; record results here

## Dependencies

T001 -> T002 -> T003 -> T004; T005 after T002; T006 after T005; T007 after T004 and T006; T008 last. US1 and US2 change together (labels and reference), so both before T008.

## Phase 6: Convergence

- [X] T009 Pin docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2-amendment-2.md to LF in .gitattributes like amendment 1 (a CRLF checkout changed its sha256 and check-v2 reported A2 and manifest.json as changed) per SC-002 (partial)
