# Tasks: Semantic merge check (MG-745)

**Input**: spec.md, plan.md, data-model.md, contracts/semantic-merge.md, research.md, quickstart.md
**Tests**: required (test-first); named tests core.r6_semantic_merge, core.r6_semantic_merge_scripted_approval.

## Phase 1: Setup

- [X] T001 Create tests/r6/semantic_merge/ and register `core.r6_semantic_merge` and `core.r6_semantic_merge_scripted_approval` (mg_core programs, pass regexes `r6_semantic_merge_check: OK` and `r6_semantic_merge_approval_check: OK`) in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Declare `SemanticFinding` (kind, rule, key, tick, bar 1-based, beat, tracks, trackNames, evidence), `kChordFitDropThreshold = 0.10`, `semanticFindings(const StagedMerge&)` and `semanticFindingJson` in include/midigenesis/workspace/merge_conflicts.h
- [X] T003 Declare `MergeCommitOptions{acceptSemantic=false}` and the `commitMerge` overload in include/midigenesis/workspace/selective_merge.h; optional `scope` argument (default "merge") on DocumentBridge::merge in include/midigenesis/workspace/document_bridge.h

## Phase 3: User Story 1 - musical clashes of a merge are reported (P1)

**Independent test**: core.r6_semantic_merge

- [X] T004 [US1] Write tests/r6/semantic_merge/semantic_merge_check.cpp first: envelopes built in code and merged with `mergeEnvelopes`; bass above lead -> `register_collision` naming both parts; new harmony part in parallel fifths with the melody -> `parallel_fifths` at the second chord's tick; octave plant -> `parallel_octaves`; chords replaced under an unchanged lead -> `chord_fit_drop` with before 1.0, after 0.25; clean merge -> 0; target with existing fifths plus an unrelated incoming change -> 0; percussion part never takes part; no chord map -> no chord_fit_drop; sort order tick, kind, key; deterministic JSON
- [X] T005 [US1] Implement `semanticFindings` in src/workspace/merge_conflicts.cpp: `theory::checkVoiceLeadingMetric` on `staged.current.score` and `staged.proposed.score` (rule -> kind map), stable track ids from track indexes, key `semantic:<kind>:<tick>:<ids joined by +>`, candidate keys not in target keys; chord fit via `analysis::melodyChordFitByTrack` (pitched non-drum tracks matched by name, drop strictly > 0.10); sort by tick, kind, key
- [X] T006 [US1] Build and run core.r6_semantic_merge until it passes

## Phase 4: User Story 2 - a flagged merge is held unless approved (P1)

**Independent test**: core.r6_semantic_merge_scripted_approval

- [X] T007 [US2] Write tests/r6/semantic_merge/semantic_merge_approval_check.cpp first: temporary workspace store with main and alt; stage a flagged merge; commit without approval -> `ws.merge.semantic`, head and version count unchanged; scripted approver commits with acceptSemantic -> stored, the revision record scope holds `accept_semantic=<n>` and the keys (at most 2000 bytes); clean merge without approval -> stored, no note; acceptance on a clean merge -> no note; conflicts plus findings -> `ws.merge.conflicts` first; runMergeAction with and without `acceptSemantic` gives the same results and report fields `semantic`, `accept_semantic`; dry run reports the hold and stores nothing
- [X] T008 [US2] Implement the hold and the recorded approval in src/workspace/selective_merge.cpp and the scope argument in src/workspace/document_bridge.cpp
- [X] T009 [US2] Add `acceptSemantic` to MergeActionRequest and `semantic` / `accept_semantic` to the report in include/midigenesis/workspace/merge_action.h and src/workspace/merge_action.cpp
- [X] T010 [US2] Add `--accept-semantic` (kFlags, params `accept_semantic`, schema and output schema) in src/cli/studio_core.cpp and src/cli/studio_branch.cpp; map `ws.merge.semantic` to exit 7; run the quickstart flagged merge with and without the flag and log both exit codes (7, 0) in the evidence
- [X] T011 [US2] Update existing tests that merge clashing material on purpose to pass acceptSemantic (lead decision L2), found by running the full suite
- [X] T012 [US2] Regenerate the studio command catalog, action audit and MCP catalogs (goldens_update) for the changed `studio branch merge` schema

## Phase 5: Polish

- [X] T013 Test-count check: `ctest --preset agent-ninja-release -N -R "^core\.r6_semantic_merge"` gives Total Tests: 2; run them
- [X] T014 Evidence under .autonomy/evidence/MG-745/ (command, exit code, log sha256, revision; no user path or credential)
- [X] T015 Checklist count 0 for specs/745-*/checklists/*.md; final report

## Dependencies

T001-T003 before US1; T004 before T005; US2 needs T005; T008 before T009 before T010; T011-T012 after T010.

## Parallel

T004 and T007 are disjoint test files and can be written together.

## Strategy

MVP = US1 (findings reported); then US2 (hold, approval, CLI).
