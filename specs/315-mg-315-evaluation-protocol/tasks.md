# Tasks: MG-315 Evaluation protocol

**Input**: spec.md, plan.md, data-model.md, contracts/evaluation-protocol-check.md, research.md
**Tests**: required (constitution V, test-first; red log before implementation).

## Phase 1: Setup

- [X] T001 Add sources S410 (WCAG 2.2), S411 (Narrator guide), S412 (Accessibility Insights for Windows), S413 (NN/g thinking aloud) to docs/research/sources.json and docs/research/source-register.md with Round 3 fields (method, alternatives, test)
- [X] T002 Allow Round 3 informs IDs (MG-302..MG-581) and the `hci`/`accessibility`/`daw-practice` categories in scripts/research_check.py using the same hunk as the MG-304 branch

## Phase 2: Foundational (tests first)

- [X] T003 Write negative self-test tests/scripts/test_evaluation_protocol_check.py planting >= 8 defect kinds (missing section, walkthrough missing field, filled result in protocol, forbidden wording outside `## Forbidden wording`, performed record missing Date/Source revision/Performer role, participant record without `Consent record` `C<n>`, e-mail or user-profile path in a record, unknown/missing source ID, fewer than 6 walkthroughs, accessibility check without evidence class)
- [X] T004 Register CTest governance.evaluation_protocol and governance.evaluation_protocol_negative in tests/CMakeLists.txt with PASS_REGULAR_EXPRESSION per contract
- [X] T005 Run self-test before the checker exists; save red log to .autonomy/evidence/MG-315/red.log

## Phase 3: US5 + US1 Checker and owner walkthroughs (P1) MVP

- [X] T006 [US5] Implement scripts/evaluation_protocol_check.py per contracts/evaluation-protocol-check.md (stdlib, offline, `--root`)
- [X] T007 [US1] Write docs/round3/evaluation/protocol.md sections: Purpose and owner decision, Evidence classes, Owner walkthrough scripts W1..W8 (fields: Journey, Preconditions, Steps, Success criteria, Features, Evidence class: owner-walkthrough, Status: pending), Record form
- [X] T008 [US1] Add docs/round3/evaluation/records/README.md describing record file naming `W<n>-<YYYY-MM-DD>.md` and the "performed requires Date, Source revision, Performer role" rule

## Phase 4: US2 Optional consenting session (P2)

- [X] T009 [US2] Add `## Optional consenting human session` to protocol.md: optional label, consent record C<n> before any observation, withdrawal and deletion, pseudonyms P<n>, local-only storage, thinking-aloud method and limits (S413)

## Phase 5: US3 Accessibility checks (P2)

- [X] T010 [US3] Add `## Accessibility checks` table (A1..) with check, threshold/command, source (S410/S411/S412), evidence class, owning feature, result `pending`

## Phase 6: US4 Local instrumentation (P3)

- [X] T011 [US4] Add `## Local instrumentation` section: opt-in, manual stopwatch/click tally or local log in records folder, deletion, no network, no telemetry

## Phase 7: Polish

- [X] T012 Add `## Owner decisions`, `## Forbidden wording`, `## Limitations`, `## Evidence status` sections to protocol.md
- [X] T013 [P] Write research note docs/round3/research/evaluation-protocol.md (scope, sources, method, limitations, evidence status)
- [X] T014 Run checker, self-test, research_check and `ctest -R "^(governance|docs)\."`; save green logs to .autonomy/evidence/MG-315/

## Dependencies

T001-T002 -> T003-T005 -> T006 -> T007..T012 -> T014. T013 parallel after T001.
MVP: Phases 1-3. Optional real validation (outside this feature): owner performing W1..W8 and recording them.
