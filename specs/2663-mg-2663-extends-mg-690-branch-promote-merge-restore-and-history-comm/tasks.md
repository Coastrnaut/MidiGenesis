# Tasks: Branch verbs on a stock song, named musical problems and line-by-line replay (MG-2663)

**Input**: spec.md, plan.md, data-model.md, contracts/semantic-text.md, quickstart.md
**Tests**: requested (`core.r6_studio_branch_stock_{semantic,hashes,stale,replay}`).

## Phase 1: Foundational

- [ ] T001 Create tests/cli/studio/branch/studio_branch_stock_check.cpp (modes semantic|hashes|stale|replay; args
  `<song.mgl> <work dir>`): import the stock song into a MemoryWorkspaceStore with a fixed clock and seeded ids (as
  core.r6_studio_script_*), a test host whose dry run opens a fresh copy, helpers `studio()`, `stateOf()`, `factsOf()`
- [ ] T002 Register `core.r6_studio_branch_stock_<mode>` for the four modes (`examples/morning_canon.mgl`, work dir in the
  binary dir, PASS_REGULAR_EXPRESSION "r6_studio_branch_stock_check: OK") in tests/core/CMakeLists.txt, and add the four
  rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops them

## Phase 2: User Story 1 - a refused merge names the musical problem (P1)

- [ ] T003 [US1] Add `std::string semanticFindingText(const SemanticFinding&)` (wording of contracts/semantic-text.md:
  parts joined ", " / " and ", unnamed part "track <id>", beat with at most two decimals) to
  include/midigenesis/workspace/merge_conflicts.h and src/workspace/merge_conflicts.cpp; add `"text"` in
  `semanticFindingJson`
- [ ] T004 [US1] Add `"text": {"type": "string"}` to the semantic item schema in src/cli/studio/studio_branch.cpp
- [ ] T005 [US1] Mode `semantic`: branch `idea` adds a copy of a pitched part a fifth higher over some bars; merge without
  `--accept-semantic` exits 7, state unchanged, every semantic item has a `text` naming the kind, both parts, bar and
  beat; with `--accept-semantic` one version is written and the report keeps the sentences; unit check of the wording for
  all four kinds, an unnamed part and three parts

## Phase 3: User Story 2 - fixed expected results and parity (P1)

- [ ] T006 [US2] Mode `hashes`: on the stock project promote a candidate, merge a branch, restore an older version; each
  head's envelope and score hash equal pinned constants; the studio's own path (stagePromotion/commitPromotion,
  stageMerge/commitMerge, restoreVersion on a DocumentBridge) on a second copy gives equal facts

## Phase 4: User Story 3 - stale bases refused (P2)

- [ ] T007 [US3] Mode `stale`: merge, promote and restore with an older `--base-revision` exit 7 with `ws.service.stale`
  (or the MG-690 stale code) and leave heads, version count, events and decisions unchanged

## Phase 5: User Story 4 - named run replays line by line (P2)

- [ ] T008 [US4] Mode `replay`: the named script `branch-verbs` (branch create, branch merge with `$ref` base, revision
  show, revision restore, history list, history search) runs with `--transcript` and pinned `--seed`/`--clock`; every
  line exit 0; `studio replay --dry-run` on a fresh copy reports outcome identical and identity rate 1

## Phase 6: Polish

- [ ] T009 Build `mg_core_tests` through the token; run the quickstart regex; pin the hashes from the first run
- [ ] T010 Run `^governance\.(interface_index|r6_test_honesty)$`; regenerate the interface index if it changed

## Dependencies

T001-T002 → T003-T005 → T006 → T007 → T008 → T009-T010. MVP: Phases 1-2.

## Phase 7: Convergence

- [ ] T011 Add a candidate and its `branch promote` line to the script `branch-verbs` per US4/AC1 (partial)
- [ ] T012 Check the replay's own `outcome`, `identity_rate` (must be present) and identical line count per FR-006 (partial)
