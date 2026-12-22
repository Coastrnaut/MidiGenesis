# Tasks: MG-3321 Instrument request realised or fallback named

**Input**: spec.md, plan.md, data-model.md, contracts/instrument-lines.md

## Phase 1: Setup

- [X] T001 Add CTest rows backlog.mg3321.ac01_requested_instrument_realised and backlog.mg3321.ac02_fallback_named (program instrument_request_check, PASS "instrument_request_check: OK") in tests/core/CMakeLists.txt; re-run the configure preset (new globbed source)

## Phase 2: Foundational

- [X] T002 Declare InstrumentRequest (word, offset, role, instrument, taken) and InstrumentEntry (request, programWanted -1 when uncatalogued, programUsed -1 when no track, realised, reason) with instrumentRequestsInPrompt, instrumentReport and instrumentEntryLine in include/midigenesis/ai/instrument_requests.h
- [X] T003 Implement the reader in src/ai/instrument_requests.cpp: the FR-001 name lists, own parts of FR-002, next-word binding (space or hyphen, the part words of clarification 3), whole words any case, one per name, at most 8, "taken" for a second name on one part

## Phase 3: User Story 1 - A named instrument is used (P1)

- [X] T004 [US1] ConstraintSet::instrumentRequests filled by compilePrompt for the Current grammar only; promptReading lists them (MG-2207 notice stops naming them), in include/midigenesis/ai/ai.h and src/ai/ai.cpp
- [X] T005 [US1] planFromConstraints: for each untaken catalogued request, add the part when missing (as the part words do) and set its TrackPlan.instrument, in src/ai/ai.cpp
- [X] T006 [US1] instrumentReport: programUsed from the first track of the part in the composed song; realised when equal to the catalogue program; instrumentEntryLine per the contract, in src/ai/instrument_requests.cpp
- [X] T007 [US1] Check: "slow hymn with choir chords" and "a ballad with a cello" realised in the composed song; planted piano chords track rejected (not realised, names program used), in tests/core_standalone/instrument_request_check.cpp

## Phase 4: User Story 2 - Fallback named (P1)

- [X] T008 [US2] Check: "a sitar lead over drums" gives fallback with the lead track's program and reason `no catalogued program for "sitar"`; a report missing the entry is rejected; a part with no track gives `no <part> track in the song`; two names for one part give `the <part> part already plays <name>`, in tests/core_standalone/instrument_request_check.cpp

## Phase 5: User Story 3 - CLI lines (P2)

- [X] T009 [US3] generate --prompt prints one `prompt instrument: ...` line per entry after the preset lines (printed only), in src/cli/main.cpp
- [X] T010 [US3] CLI tests cli.mg3321.instrument_realised_line and cli.mg3321.instrument_fallback_line in tests/cli/CMakeLists.txt (core-step dropped rows if the core build registers them)

## Phase 6: Polish

- [X] T011 Byte-identity check: for every prompt of a fixed list without names (prompt-key and tempo check prompts) the plan JSON equals the plan made with instrumentRequests cleared; Round1 compile has no requests, in tests/core_standalone/instrument_request_check.cpp
- [X] T012 Document the reader beside the key/tempo grammar comment in include/midigenesis/ai/ai.h and docs/cli/README.md (generate --prompt lines); build mg_core_tests midigenesis; run `^(backlog\.mg3321\.|cli\.mg3321\.|core\.prompt_|cli\.prompt_|backlog\.mg3329\.|cli\.mg3329\.)`

## Dependencies

T001-T003 first; T004-T006 before T007-T011; T009 before T010; T012 last.

## Phase 6: Replay unchanged (lead brief rule)

- [X] T013 Gate the planner on ConstraintSet::newBrief (set only by generate --prompt) in include/midigenesis/ai/ai.h, src/ai/ai.cpp, src/cli/main.cpp; check that three stored briefs with names replay byte-identical and plan differently as new briefs in tests/core_standalone/instrument_request_check.cpp
- [X] T014 Play the planned instrument: SongPlan::instrumentsApplied (JSON "instruments_applied", written only when true; absent = stored plans keep their programs) set by the planner for a new brief; requestFromPlan passes the tracks' instruments as ComposeRequest::instrumentOverride (empty = as before), used by the preset roles path in include/midigenesis/ai/ai.h, src/ai/ai.cpp, include/midigenesis/generators/song.h, src/generators/song.cpp (found by the ac01 check: the preset's bass and lead programs were kept)
