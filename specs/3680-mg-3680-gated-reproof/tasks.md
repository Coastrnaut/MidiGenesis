# Tasks: Re-proof of prototype factory songs and title steps on the gated build (MG-3680)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/reprove-cli.md
**Tests**: requested by the spec (FR-013, SC-002): planted fixtures per quarantine code.

## Phase 1: Setup

- [X] T001 Declare the re-proof API (plan and item structs, `Build {id, program_sha256}`, `ReproveOptions`, `reprove()`,
  `compareRecords()`, schemas `mg.factory.reprove.plan/1` and `mg.factory.reprove/1`, the eight `reprove.*` codes) in
  include/midigenesis/orchestration/factory_reprove.h

## Phase 2: Foundational

- [X] T002 Extract the in-memory post computation `computeAttempt` from `postReply` (record plus attempt files as bytes, no
  writes) and make `postReply` write its result unchanged, in include/midigenesis/orchestration/factory_post.h and
  src/orchestration/factory_post.cpp
- [X] T003 Implement `compareRecords` (numbers |a-b| <= 1e-12 x max(1,|a|,|b|), everything else exact, catalogue inputs as
  sorted hash lists, differences `{path, kind, archived, reproved}` capped at 200 with `differences_truncated`) in
  src/orchestration/factory_reprove.cpp

## Phase 3: User Story 1 and 2 - songs reproved or quarantined (P1)

**Independent test**: a fixture song re-proves with 0 differences; planted changes quarantine with their codes.

- [X] T004 [US1] Implement plan reading and validation ("at most 10000 items", "16 MiB", unique ids, kinds song|step,
  required fields, attempt exists, holdout guard; `factory.usage`) in src/orchestration/factory_reprove.cpp
- [X] T005 [US1] Implement song re-proof: record check (`reprove.record_problem`), reply and input hash checks
  (`reprove.input_mismatch`, run skipped), `computeAttempt` on the archived reply, compare (`reprove.score_differs`,
  `reprove.decision_differs`), builds made/reproved, purpose from the record header, optional `scored_build` split, in
  src/orchestration/factory_reprove.cpp
- [X] T006 [US2] Write core check tests for songs (clean re-proof, 1e-15 pass, 1e-6 score, changed reason code, changed
  reply, missing catalogue, broken record, folder unchanged, purpose dev kept) in
  tests/core_standalone/factory_reprove_check.cpp and register `core.factory_reprove` in tests/core/CMakeLists.txt

## Phase 4: User Story 3 - title steps and build splits (P2)

**Independent test**: synthetic steps reproved, split, MIDI-changed, binding-mismatched and not rescored.

- [X] T007 [US3] Implement step re-proof: chart re-build and MIDI byte compare (`reprove.midi_differs`), MG-3652 binding
  check (`reprove.binding`), verdict hash against the binding, re-verdict compare or `reprove.not_rescored`, made/scored/
  reproved builds, `reprove.build_split` and the `build_splits` list, in src/orchestration/factory_reprove.cpp
- [X] T008 [US3] Add step cases to tests/core_standalone/factory_reprove_check.cpp

## Phase 5: User Story 4 - report and CLI (P2)

- [X] T009 [US4] Write the report write-once and atomically (new folder, not inside a song folder, temporary name then
  rename; totals, plan sha256, `purpose_changed: false`) in src/orchestration/factory_reprove.cpp
- [X] T010 [US4] Add `midigenesis factory reprove --plan FILE --out DIR [--json]` (re-proving build from
  `mg::envelope::thisBuild`, exit 0/5/2/3) in src/cli/factory_post_cli.cpp and its dispatch in src/cli/main.cpp
- [X] T011 [US4] CLI test (record init, post a fixture reply, re-prove exit 0 with purpose dev and both builds, planted copy
  exit 5, existing out folder exit 2) in tests/cli/factory_reprove.cmake, registered as `cli.factory_reprove` in
  tests/cli/CMakeLists.txt

## Phase 6: Polish

- [X] T012 Document the command, plan and report in docs/cli/README.md ("Factory re-proof (MG-3680)") and run the targeted
  tests (`core.factory_*`, `cli.factory_*`)

## Phase 7: Named build-split cases (lead, Codex round 9 follow-up)

- [ ] T013 Disclose within-tolerance number drift in compareRecords and in each result (`drift`), in
  include/midigenesis/orchestration/factory_reprove.h and src/orchestration/factory_reprove.cpp
- [ ] T014 [US3] Made/scored parity proof for build splits (`made_verdict`; parity not_proved|failed|proved in the result
  and in `build_splits`; only a proved split clears `reprove.build_split`) in src/orchestration/factory_reprove.cpp
- [ ] T015 [US3] Named cases 023-s003, 026-s003, 131-s003 as dev stand-ins (no proof, failing proof) and a proved stand-in
  with drift, in tests/cli/factory_reprove.cmake; drift cases in tests/core_standalone/factory_reprove_check.cpp; docs in
  docs/cli/README.md

## Implementation notes

- T006 and T008: the comparison rule, plan refusals, item quarantine and report write-once cases are in the core check
  (core.factory_reprove); the song and step scenarios that need the dev chart fixture (clean re-proof, folder unchanged,
  purpose dev, missing and different pin, edited archive, build split, MIDI differs, binding, not rescored, 1e-6 score,
  changed outcome, 1e-15 reproved) are in tests/cli/factory_reprove.cmake (cli.factory_reprove). A planted score change
  inside a song archive is caught by the MG-3659 record check first (reprove.record_problem), so score and decision
  differences are planted through verdicts and the comparison check.

## Dependencies

T001 → T002, T003 → T004 → T005 → T006; T005 → T007 → T008; T005, T007 → T009 → T010 → T011 → T012. US1/US2 is the MVP.
Parallel: T003 with T002 (different files); T006 and T008 share one file (sequential).
