# Tasks: MG-1621 a merge with a theory finding waits for the person's approval

**CTest regex**: `^backlog\.cap_0225\.ac03_merge_waits_for_finding_approval$`
**Area regex**: `^(backlog\.cap_0225|core\.r6_semantic_merge)` (MG-745's check must stay green unchanged).

**Planted faults** (local, reverted before any commit; each must make the test fail):
- `planted-unlisted` (ledger fail text): `commitMerge` skips the semantic check -> the merge stores without approval.
- `planted-missing-key`: the refusal message drops the last key -> "every key in the message" fails.
- `planted-half-key`: the old `scope.resize(kMaxScopeBytes)` cut is restored -> a cut key is not a whole finding key.
- `planted-wrong-more`: "+<m> more" counts the listed keys instead of the left-out ones -> m check fails.

## Phase 1: Setup

- [X] T001 Merge main into the slot branch; build Release with the build token

## Phase 2: User Story 1 - No merge hides a theory finding (P1)

**Independent test**: planted merge refused with every key listed, stored with the approval recorded; 200-finding merge records whole keys and "+<m> more".

- [X] T002 [US1] src/workspace/selective_merge.cpp: add file-local `joinKeysWithin(std::string prefix, const std::vector<SemanticFinding>&,
  std::size_t limit)` that appends ", "-separated whole keys while prefix + keys + reserve for " +<m> more" fits `limit`, then " +<m> more"
  when keys are left out; in `commitMerge` (964-983) build the message with limit `kMaxReasonBytes` and the scope with `kMaxScopeBytes`
  ("record ... at most 2000 bytes"; byte-identical to today when everything fits); drop both `resize` calls
- [X] T003 [US1] Create tests/workspace/semantic_merge/merge_finding_approval_check.cpp (header "MG-1621
  backlog.cap_0225.ac03_merge_waits_for_finding_approval"; helpers copied from semantic_merge_approval_check.cpp: `addNote`, `melody`,
  `addHarmony`, `versions`, `headScope`, branch helper): (1) harmony 7 below -> `runMergeAction` stage-only report `semantic` non-empty; apply
  without `acceptSemantic` -> ws.merge.semantic, message contains every key of `semanticFindings`, version count unchanged; with it -> +1 version,
  scope == "merge; accept_semantic=<n>: " + all keys joined by ", "; (2) melody and harmony of 200 quarter notes moving in parallel fifths (assert `semanticFindings` gives at least 100 findings) ->
  approved scope size <= 2000, prefix "merge; accept_semantic=<n>:", each listed key is in `semanticFindings`, suffix " +<m> more" with m = n -
  listed; the refusal message ends the same way and is <= 2000 bytes; (3) clean branch -> scope "merge"; print `merge_finding_approval_check: OK`
  (2026-12-24: the first run, group-logs/g2/test-1.log, ended with exit 3 and no word: `versions` asked for 100000 history
  entries, the service allows 1..1000, and the Result taken on error threw; the check now asks for 1000 and names an exception)
- [X] T004 [US1] tests/core/CMakeLists.txt after line 485: comment "# MG-1621 (CAP-0225 AC-3)", `mg_test_program(mg_core_tests
  merge_finding_approval_check ${PROJECT_SOURCE_DIR}/tests/workspace/semantic_merge/merge_finding_approval_check.cpp)`,
  `target_link_libraries(... PRIVATE mg_core)`, `mg_apply_flags(...)`, `add_test(NAME backlog.cap_0225.ac03_merge_waits_for_finding_approval
  COMMAND mg_core_tests merge_finding_approval_check)`, `set_tests_properties(... TIMEOUT 300 PASS_REGULAR_EXPRESSION
  "merge_finding_approval_check: OK")`; a row in tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the gate core filter drops it

## Phase 3: Polish

  Note (2026-12-23, group 2): T002-T004 written in the code copy (joinKeysWithin in selective_merge.cpp, the new check and its
  registration), not yet built or run, so the boxes stay open. Planted faults as patches:
  C:/GIT/MidiGenesis-tmp/spec-handover/planted-1621-{unlisted,missing-key,half-key,wrong-more}.patch. mg_core_tests is
  already covered by an honesty entry; a row in core-step-dropped-tests.tsv as for the other backlog.* core tests.
- [X] T005 Run the CTest regex and the area regex through the test token; apply each planted fault, confirm failure, revert
  (2026-12-24 at 79590acdb1's parent: `^(backlog\.cap_0225|core\.r6_semantic_merge)` 4 of 4 passed, group-logs/g2/test-2.log;
  plants in C:/GIT/MidiGenesis-tmp/spec-handover/MG-1621-plants-run-2026-12-24/: unlisted and missing-key turn
  backlog.cap_0225.ac03 and core.r6_semantic_merge_scripted_approval red, half-key and wrong-more only backlog.cap_0225.ac03;
  the slot was clean after each)
- [X] T006 Report (2026-12-24: in the group-2 builder's report to the lead; converge.md first look)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006. T003 may be written beside T002.

## Strategy

About 1 h. Qt-free; offline; no provider, spend or metric rows; no GUI change.
