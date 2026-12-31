# Tasks: Unlocatable critique rounds carry no bar (MG-2672)

**Feature CTest regex**: `^backlog\.r8_399\.ac01$` (targeted with `^core\.durable_critique` and `^core\.agent_findings$`)
**Planted faults** (each must make the test fail, then be reverted):
- PF-1: the round builder keeps the default citation (bar 1, bars 1) when the target finding is missing (MG-701 state).
- PF-2: `citationToJson` writes `bar`/`bars` for an unlocated citation.
- PF-3: the agent-findings critique-round branch ignores `located` and resolves a target at bar 1.

## Phase 1: Setup

- [ ] T001 Create tests/core_standalone/mg2672_unlocated_critique_check.cpp printing `mg2672_unlocated_critique_check: OK`; register `backlog.r8_399.ac01` in tests/workspace/CMakeLists.txt beside `core.durable_critique_standalone` (PASS_REGULAR_EXPRESSION, TIMEOUT 300); add the name to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted) if the core filter drops it and a reviewed entry to tests/r6/end_user_paths/honesty-reasons.json.
  Note in place of the reviewed entry (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, sha256 fd8a6bc80f, read at cd0451833d; box left open for a re-read): No honesty entry is needed: governance.r6_test_honesty passes without one.

## Phase 2: Foundational

- [ ] T002 Add `bool located = true;` to `CritiqueCitation` in include/midigenesis/orchestration/durable_critique.h ("default true"; part of `operator==`).

## Phase 3: User Story 1 - unlocated round shows no bar (P1)

- [ ] T003 [US1] In src/orchestration/durable_critique.cpp set `rec.citation.located = false` when `findFinding` returns null or the finding has bar < 1 or bars < 1 (keep metric/kind/track from the inner round when known); keep/rollback logic unchanged.
- [ ] T004 [US1] In `citationToJson` write `"located": false` and omit `bar`/`bars` only for unlocated citations; in `citationFromJson` read `located` (default true) and ignore `bar`/`bars` when false.
- [ ] T005 [US1] In the citation check (the `orch.critique.citation` functions in src/orchestration/durable_critique.cpp) return `orch.critique.citation` "the citation is not located" for an unlocated citation before any bar comparison.
- [ ] T006 [US1] Add `bool located = true;` to `AgentFinding` in include/midigenesis/orchestration/agent_findings.h; in src/orchestration/agent_findings.cpp copy `c.located` in the `kCritiqueRoundEvent` branch, append " (not located in the song)" to the explanation, skip `resolveTarget` for unlocated findings and set `target.inSong = false`; make `NavigationTarget::text()` return "not located in the song" for such a target.
- [ ] T007 [US1] Write the check: (a) a planted loop whose inner round targets a finding id absent from the measured critique stores a record with `located:false` and no bar; (b) agent findings from it have no target and the text; (c) a located round's JSON is byte-identical to a golden made from the pre-feature encoder; (d) an old record without `located` round-trips byte-identically; (e) a record with `located:false` plus a stray `bar` re-serialises without it; (f) the citation check refuses the unlocated citation; (g) a loop interrupted after the unlocated round and resumed
  writes the same record bytes as an uninterrupted run. Plant PF-1..PF-3, see each fail, revert.

## Phase 4: Polish

- [ ] T008 Note the unlocated case in the header comment of include/midigenesis/orchestration/durable_critique.h (pointing at specs/2672-mg-2672-extends-mg-701-frozen-critique-statement-generator-for-check/contracts/critique-round-citation.md); GUI highlight confirmation is left to the studio window slot split.
- [ ] T009 Run `ctest --preset agent-ninja-release -R "^backlog\.r8_399\.ac01$|^core\.durable_critique|^core\.agent_findings$|^governance\.(interface_index|r6_test_honesty)$" -j 8 --timeout 900` through the test token.

## Dependencies

T001-T002, then T003-T006 (T004 and T006 touch different files: [P] possible), T007, T008-T009.

## Implementation strategy

One story; MVP is the whole feature (about 1.5 h). AC-2 has no task (covered; limitation recorded in the spec).

## Phase 5: Convergence

- [ ] T010 Give the citation checks a product caller or record that they are test-only: `verifyFindingCitation` (src/orchestration/durable_critique.cpp:643) is reached only from `verifyDashboardFindings` (src/orchestration/reviewer_dashboard.cpp:318), which nothing in src/ calls, and `verifyToolCitation` (:660) has no caller in src/; wire the check where a critique round or dashboard is verified for the person (CLI/MCP/studio) and cover that path in a gate test, per FR-005 (partial)
