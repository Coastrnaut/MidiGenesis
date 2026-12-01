# Tasks: MG-507 Candidate branch promotion

**Input**: spec.md, plan.md, data-model.md, contracts/candidate-branch.md, research.md, quickstart.md
**Tests**: required (constitution V, test-first). Real-validation (owner audition of an alternative) is optional and
separate; no automated test claims it.

## Phase 1: Setup

- [X] T001 Register source S900 and the research note docs/round3/research/mg-507-candidate-branch-promotion.md; run `python -I scripts/research_check.py`
- [X] T002 Create tests/candidate_decisions.cmake and include it from tests/CMakeLists.txt (Qt-free checks in every preset)

## Phase 2: Foundational (test first)

- [X] T003 Write the failing core check tests/core_standalone/candidate_branch_promotion_check.cpp (fixture: main v1 with a locked note, two MG-363 candidates of role bass, main advanced; oracle: all branch records, main history ids, undo state, blob/event/decision counts) and register `core.candidate_branch_promotion_standalone`
- [X] T004 Declare the interface in include/midigenesis/orchestration/candidate_branch.h per contracts/candidate-branch.md (stubs absent) and record the red build in .autonomy/evidence/MG-507/red-phase.log

## Phase 3: User Story 1 - Keep the selected candidate as a named alternative (P1)

**Independent test**: promote by record and by version; main token and every other branch identical; head == candidate; hash retained.

- [X] T005 [US1] Implement `resolveSelection` (version id `rev_...` or 64-hex record hash; expectedHash required and equal to the envelope hash -> else `ws.promote.hash`; record must name version and hash -> else `cand.integrity`; assistant author -> else `ws.promote.candidate`) in src/orchestration/candidate_branch.cpp
- [X] T006 [US1] Implement `suggestAlternativeName` ("<role> alternative", then " 2", " 3"..., ASCII case-insensitive, <= 128 bytes) in src/orchestration/candidate_branch.cpp
- [X] T007 [US1] Implement `keepAsAlternative` (capture branch records and main token, call `WorkspaceService::promoteCandidate` with the record hash, re-read, fill `BranchPromotionReceipt`) in src/orchestration/candidate_branch.cpp
- [X] T008 [US1] Cover SC-001/SC-002 assertions (main token before == after, unchanged branch list, head and fork point == candidate, hash equal) in tests/core_standalone/candidate_branch_promotion_check.cpp

## Phase 4: User Story 2 - See where an alternative came from (P1)

**Independent test**: origin fields present and verified; main and person alternatives report no origin; two alternatives of one candidate both listed.

- [X] T009 [US2] Implement `alternativeOrigin` and `alternativesOfCandidate` from `candidate.promoted` payloads (mode alternative), attaching the MG-363 record and re-verifying content, in src/orchestration/candidate_branch.cpp
- [X] T010 [US2] Add origin assertions (fields, `verified`, nullopt for main and a person's alternative, double promotion) in tests/core_standalone/candidate_branch_promotion_check.cpp

## Phase 5: User Story 3 - Refusals change nothing (P2)

- [X] T011 [US3] Add refusal cases (empty/malformed selection `cand.select`, unknown version, person's version, wrong hash, record of another version, taken name in another case, agent caller, read-only store) each comparing the whole oracle, in tests/core_standalone/candidate_branch_promotion_check.cpp

## Phase 6: Studio entry (FR-008)

- [X] T012 Write the failing offscreen test tests/gui/test_candidate_decisions_panel.cpp (spoken names, list rows as text, Alt+K keeps the selected candidate under the suggested name, origin text shown, main unchanged)
- [X] T013 Implement src/gui/candidate_decisions_panel.{h,cpp} (list of candidate versions with role, provider, status; editable name field prefilled with the suggestion; Keep as alternative button with mnemonic; origin label)
- [X] T014 Add Edit > Candidate decisions... in src/gui/mainwindow.{h,cpp} opening the panel over the attached workspace; regenerate docs/round3/ux inventory with scripts/ux_inventory.py

## Phase 7: Polish

- [X] T015 [P] Add the edit-path row (branch | keepAsAlternative | src/orchestration/candidate_branch.cpp | promoteCandidate | user) to docs/round3/architecture/edit-paths.md; run `python -I scripts/edit_paths_check.py`
- [X] T016 Build Release, run targeted tests and MG-388 regression; build the Qt-free core in Release and run the core check; save logs and source revision under .autonomy/evidence/MG-507/

## Dependencies

T001-T002 -> T003-T004 -> US1 (T005-T008) -> US2 (T009-T010) -> US3 (T011) -> T012-T014 -> T015-T016. US2 and US3 depend
on US1's module; T015 is independent.

## Parallel examples

T001 and T002 in parallel; T015 in parallel with T012-T014.

## Implementation strategy

MVP is US1 (core keep-as-alternative with receipt); US2 adds the durable origin; the panel exposes both.

## Phase 8: Convergence

- [X] T017 Cover the edge case "selection names a candidate whose version was removed by an explicit MG-389 cleanup" (refused, nothing stored) in tests/core_standalone/candidate_branch_promotion_check.cpp per spec Edge Cases (partial)
