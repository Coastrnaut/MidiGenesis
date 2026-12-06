# Tasks: Deterministic brief paraphrase templates (MG-713)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/paraphrase-set.md
**Tests**: test-first; named tests `governance.r6_paraphrase_set`, `governance.r6_paraphrase_targets`,
`governance.r6_paraphrase_typology`.

## Phase 1: Setup

- [X] T001 Register the three CTests in tests/governance/CMakeLists.txt (`python -I scripts/experiments/validity.py paraphrase check-set|check-targets|check-typology --self-test`, pass expressions per contract)

## Phase 2: Foundational

- [X] T002 Add the typology list (25 classes), the frozen used-class list and the template table to scripts/experiments/validity.py (research D1, D2)

## Phase 3: User Story 1 - Paraphrased briefs with the same targets (P1)

- [X] T003 [US1] Write the audit (canonical mentions) and `check-targets` with self-test cases (changed tempo, dropped metre, changed key) in scripts/experiments/validity.py
- [X] T004 [US1] Write the seeded generator, `write` and `check-set` (byte-identical, manifest, set hash, self-test with an altered file) in scripts/experiments/validity.py
- [X] T005 [US1] Run `paraphrase write`; commit tests/r6/metamorphic/briefs/main-NN.json and manifest.json

## Phase 4: User Story 2 - Classes from a published typology (P1)

- [X] T006 [US2] Write tests/r6/metamorphic/briefs/README.md (used classes, every excluded class with its reason, scope forms without a class, template list, regeneration) before `write` hashes it
- [X] T007 [US2] Write `check-typology` with self-test (untagged, double-tagged, unknown class, README missing a class) in scripts/experiments/validity.py

## Phase 5: Polish

- [X] T008 Reconfigure, run the three CTests; record .autonomy/evidence/MG-713/evidence.txt
- [X] T009 Update the plan's Known issues with counts per template

## Dependencies

T001 -> T002 -> T003 -> T004 -> T006 -> T005 -> T007 -> T008 -> T009 (T006 before T005: the manifest hashes the
README). Single file for code: no parallel tasks.

## Implementation strategy

MVP = US1; US2 adds the typology check on the same table.

## Converge (2026-12-05)

Assessed FR-001..FR-011 and SC-001..SC-004 against the code and files: all built (240 paraphrases, 3 CTests pass,
manifest committed, pins rule added for tests/r6/metamorphic/briefs/*.json). No remaining work. Status: converged.
