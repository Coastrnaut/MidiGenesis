---

description: "Task list for MG-3497"
---

# Tasks: MG-3497 7/8 groupings by role, hat density apart, hats rewritten alone

**Input**: spec.md, plan.md, research.md, quickstart.md in `specs/3497-mg-3497-additive-metre-clauses/`

Task ids keep their 2026-12-12 numbers; T011 is new.

## Phase 1: User Story 1 - implementation (P1, 2026-12-12)

- [X] T001 [US1] hatsPerUnit in AdditiveDrumSpec and additiveDrumPattern in include/midigenesis/generators/rhythm_guide.h and src/generators/textures/rhythm_guide.cpp
- [X] T002 [US1] countAdditiveHits, rewriteAdditiveHats, compareAdditiveGroupings in src/generators/textures/rhythm_guide.cpp
- [X] T003 [US1] `midigenesis additive-compare` in src/cli/main.cpp and its row in docs/cli/README.md
- [X] T004 [US1] order_sites rows for the new sorts in tests/core_standalone/order_sites.tsv
- [X] T005 [US1] Tests (written and compiled): tests/core_standalone/additive_groupings_check.cpp parts roles, counts, hats; tests/cli/cli/additive_compare.cmake

## Phase 2: Second read (lead 2026-12-12 23:48)

- [X] T008 [US1] rewriteAdditiveHats keeps locked hats, puts no hat on top of one, reports replaced, open, pedal, locked and added hats in src/generators/textures/rhythm_guide.cpp
- [X] T009 [US1] additive-compare: whole-number options (`--bars 2x` and words exit 2), README exit codes 0/1/2/3/5 in src/cli/main.cpp and docs/cli/README.md
- [X] T010 [US1] Tests (written and compiled): additive_groupings_check hats (locked hat), cli.additive_compare (--out, exit 2), cli.song_from_source part 6, TestMcpRhythm::additiveDrumsReachable in tests/unit/test_mcp_rhythm.cpp
- [X] T006 [US1] song-from-source plan keys `additive_groups` and `hats_per_unit`; MCP `rhythm.drums` `additive_groups`/`hats_per_unit`; `additive-compare --out FOLDER`

## Phase 3: Verification (2026-12-21)

- [X] T007 After the final `git merge main`, build `mg_core_tests midigenesis mg_qt_tests` and run `ctest -R "^(generators\.additive_(groupings_by_role|counts_from_notes|hats_rewrite_keeps_kicks)|cli\.(additive_compare|song_from_source)|test_mcp_rhythm)$"` through the tokens (quickstart.md); all six pass (2026-12-21: all six pass on the slot build; rerun after the final merge)
- [X] T011 Planted fault (local, reverted): make rewriteAdditiveHats in src/generators/textures/rhythm_guide.cpp also drop a kick in the span; `generators.additive_hats_rewrite_keeps_kicks` fails; rebuild after reverting (caught: CHECK nonHats(drums) == nonHats(out) fails at additive_groupings_check.cpp:116)

## Dependencies

T001-T010 done; T007 → T011.

## Implementation Strategy

Verification only; a failing test reopens the matching implementation task as a new task in a Convergence phase.
