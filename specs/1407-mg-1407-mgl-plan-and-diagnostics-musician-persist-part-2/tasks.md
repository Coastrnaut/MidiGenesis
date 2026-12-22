# Tasks: Name the offending item in failure reports (MG-1407, AC-2)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/finding-identity.md
**Tests**: requested by the ledger (core.diagnostic.stable_id_and_name with a planted fault).

## Phase 1: Setup

- [X] T001 Write specs/1407-mg-1407-mgl-plan-and-diagnostics-musician-persist-part-2/RESUME.md (done, next step, commands)

## Phase 2: Foundational

- [X] T002 In include/midigenesis/mgl/grammar_fuzz.h add `code` ("mgl.fuzz.<kind>", never the case number or seed) and `name` (non-empty offending item) to GrammarFuzzFinding, and declare `std::vector<std::string> findingIdentities(const GrammarFuzzReport&)` (sorted unique "code\tname")

## Phase 3: User Story 1 - the same fault reads the same in two runs (P1)

**Independent test**: core.diagnostic.stable_id_and_name

- [X] T003 [US1] In src/mgl/grammar_fuzz.cpp set code and name at every finding site per contracts/finding-identity.md (exception/timeout/unbounded/roundtrip: the case's production; unsanitized/disagreement: the diagnostic code; expectation: the mutation class; stability: the variant; harness exception: `harness`); robustness findings copied at the checkInput site get the case's production unless they carry a code
- [X] T004 [US1] In src/mgl/grammar_fuzz.cpp reportJson writes `code` and `name` beside kind, stage, case, detail; implement findingIdentities
- [X] T005 [US1] Add tests/r6/mgl/fuzz/diagnostic_stable_id_name_mg1407_check.cpp registered as core.diagnostic.stable_id_and_name in tests/core/CMakeLists.txt: a parse fault planted on one production at two seeds gives equal identity sets {mgl.fuzz.exception, <production>} with differing case numbers; every finding has non-empty code and name without the case number; clean run has no findings; planted fault: identities built with the case number differ between the runs and are caught

## Phase 4: Polish

- [X] T006 Build mg_core_tests through the build token; run `^(core\.diagnostic\.stable_id_and_name|core\.r6_mgl_grammar_fuzz)` and the mgl fuzz CLI tests; record results in specs/1407-mg-1407-mgl-plan-and-diagnostics-musician-persist-part-2/evidence/run.md; remove RESUME.md

## Dependencies

T001, T002 first; T003, T004 after T002; T005 after T003-T004; T006 last. No [P] tasks (one source file).

## Implementation strategy

MVP is US1 (the only story).

## Phase 5: Convergence

- [ ] T007 State in spec.md FR-002 that an unsanitized finding about raw text (no diagnostic code) names the case's production, as src/mgl/grammar_fuzz.cpp and the contract do, per FR-002 (partial)
