# Tasks: Final readiness (phase 7)

**Input**: `specs/1098-mg-1098-final-readiness/` (plan, spec, research, data-model, contracts/final-readiness.md, quickstart)
**Tests**: requested (FR-011 planted sets with hand-written expectations); written before the driver.
**Start rule**: X06. Implement waits for MG-1002, MG-1003, MG-1051, MG-1097 and MG-1100 (schedule rule 2).

## Phase 1: Setup

- [ ] T001 Confirm cmake/integration_review.cmake (mg.integration/2), `mg_ledger spec-history verify`, cmake/release_candidate.cmake and tools/release/checklist.json are on the base; note SHAs in the plan divergence note (no FR/SC change)

## Phase 2: Foundational

- [ ] T002 [P] Create tools/release/templates/signoff.json: schema "mg.signoff/1", role pm | qa | research, kind review_signoff | research_signoff, area, candidate (40-hex), verdict approve | decline, words, time (ISO-8601 with offset)
- [ ] T003 [P] Create tools/release/templates/protocol_handoff.json: schema "mg.protocol_handoff/1", candidate, binaries[] {name, path, sha256}, commands[] {name, argv}, readiness[] {check, status}; no other top-level keys
- [ ] T004 Write tests/governance/r8/final_readiness/expected.tsv by hand for the ten FR-011 sets (set, mode, expected status or exit, reason fragment)
- [ ] T005 Write tests/governance/r8/final_readiness.cmake: planted git repositories as in tests/governance/repo_structure/release_candidate.cmake, one run per set, compare with expected.tsv, print `final_readiness_fixture: OK`; register `governance.r8_final_readiness` in tests/governance/CMakeLists.txt beside the other r8 tests (S1 order; SKIPPED without git; TIMEOUT 300)

## Phase 3: User Story 1 - Drift and lineage on the exact candidate (P1) MVP

**Independent test**: sets drifted, disallowed_path, broken_citation, stale_review give their expected statuses.

- [ ] T006 [US1] Add planted sets drifted, disallowed_path, broken_citation, stale_review under tests/governance/r8/final_readiness/
- [ ] T007 [US1] Implement `-DMODE=lineage` in cmake/final_readiness.cmake: run `mg_ledger --root <SOURCE> spec-history verify`, bind its log as authority `trace_report` via release_candidate.cmake -DMODE=bind (status technical_pass only on its success line; else blocker naming the feature) (FR-003)
- [ ] T008 [US1] Implement `-DMODE=integration`: run integration_review.cmake with BASE, CANDIDATE=HEAD and REVIEW (pin from the review file; exit 2 -> not_run), bind its log with GATE_MANIFEST as the integration `gate_manifest` record, status = worse of review and gate; BLOCKED -> blocker with the review reason (FR-002)
- [ ] T009 [US1] Implement `-DMODE=ci`: bind the Windows, Linux and macOS run records as `ci_run`; any run for another SHA -> stale; a rerun-only gate -> passed_on_rerun (FR-004)

## Phase 4: User Story 2 - Signoffs and owner decision (P1)

**Independent test**: sets no_owner, owner_other_sha, research_wrong_recorder give HOLD or rejection; the full set gives `authorized: merge`.

- [ ] T010 [US2] Add planted sets no_owner, owner_other_sha, research_wrong_recorder, ci_other_sha, rerun_only_gate and a full passing set
- [ ] T011 [US2] Implement `-DMODE=signoff`: validate signoff.json; `research_signoff` only with role research; decline -> blocker with the words; owner authorization files pass through unchanged in MG-1051 format (FR-005, FR-006, FR-007)
- [ ] T012 [US2] Implement `-DMODE=record`: first copy the MG-1097 qualification records from .autonomy/evidence/MG-1097/<sha>/ into the MG-1098 evidence folder unchanged (records for another SHA stay and evaluate as stale, entering the reopen list); then run release_candidate.cmake -DMODE=evaluate with ACTION merge; write readiness.txt (areas, evidence files, decision, reopen list of stale records with their bound SHA) into .autonomy/evidence/MG-1098/<sha>/; pass the evaluation exit code through; never merge, tag or push (FR-008, FR-012)

## Phase 5: User Story 3 - Science review and protocol handoff (P2)

**Independent test**: handoff_outcome set is refused; a clean package passes under the offline probe.

- [ ] T013 [US3] Add planted sets handoff_outcome (a nested key `study_result`) and handoff_clean (a `score` command name as a value)
- [ ] T014 [US3] Implement `-DMODE=handoff`: hash BINARIES, copy COMMANDS, copy readiness lines; write protocol_handoff.json; refuse any key at any depth whose lower-case name contains result, outcome, score, response, transcript, tokens, cost, spend or usd; values are not matched (FR-009, FR-010)
- [ ] T015 [US3] Run the handoff_clean set under `mg_repo_check offline-probe watch --deny-loopback` in final_readiness.cmake to show zero connections (FR-009)

## Phase 6: Polish

- [ ] T016 Run `governance.r8_final_readiness` and `^(governance|docs)\.` through the test token (cycle-time rule 2)
- [ ] T017 Confirm no change to cmake/integration_review.cmake, tools/ledger, cmake/release_candidate.cmake or tools/release/checklist.json (FR-012)
- [ ] T018 On the X06 candidate: bind the documentation `docs_check` from the MG-1053 count and link check log of MG-1100's final documents (engineering recorder, via release_candidate.cmake -DMODE=bind); run lineage, integration, ci; collect PM, QA and research signoffs and the owner merge authorization; run handoff and give the package to research; run record and report the decision to the PM

## Dependencies

Phase 2 before stories; US1 and US3 independent; US2's record mode needs US1 bindings for a complete set.

## Parallel examples

T002 and T003; T006, T010 and T013 (separate planted folders).

## Implementation strategy

MVP: US1 (drift and lineage bound). Then signoffs and decision, then the handoff. Commit after each task.
