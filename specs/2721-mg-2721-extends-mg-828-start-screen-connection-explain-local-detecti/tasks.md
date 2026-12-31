# Tasks: MG-2721 One end-user journey for the RP-178 fixes (extends MG-828)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/journey-output.md

**Feature test regex**: `^(backlog\.r8_448\.ac01|backlog\.r8_448\.ac01_plants|core\.r6_online_offer_withdraw|core\.r6_lock_by_track_id|core\.r6_smf_import_markers|unit\.r6_mcp_validate_matches_cli|core\.r6_cancel_is_per_request|core\.r6_role_request_journalled|core\.r6_approval_provenance)$`
(the predecessor tests stay green; the journey adds ac01 and ac01_plants.)

**Planted faults** (research.md R3), run by `--plant <step>`; each must fail at its own step and no earlier one:
- P1 offer: `withdraw` skipped, mode stays `accepted` (MG-828 reverted).
- P2 markers: marker meta events stripped before import (pre-MG-830).
- P3 locks: lock applied by name "Piano", the first Piano's edit is refused (pre-MG-829).
- P4 validate: the tool gets the plan with one empty line before it (MG-831 parity broken: the two read another text).
- P5 cancel: cancel applied to the provider, request 2 unanswered (pre-MG-832).
- P6 spend: limit check bypassed, the scripted provider records a send over the limit (pre-MG-833).
- P7 promote: draft head forced onto main, the main edit is lost (pre-MG-834).

Tests are the deliverable (FR-005). Mocks and scripted providers only, so nothing goes out and 0 USD is spent (by construction, SC-003).

## Phase 1: Setup

- [ ] T001 Create tests/r6/rp178_journey/SOURCES.md mapping each step to its predecessor id, test name and fixture path (tests/r6/midi_fidelity, tests/r6/locks_identity, tests/r6/mgl_parity/corpus, tests/r6/provider_cancel, tests/r6/spend_safety, tests/r6/drafts_provenance, tests/core_standalone/r6_online_offer_withdraw_check.cpp)

## Phase 2: User Story 1 - One session exercises every fix in order (P1)

- [ ] T002 [US1] Write tests/r6/rp178_journey/rp178_journey_check.cpp skeleton: arguments `<ws_mcp> <ws> <workdir> [--plant P]`, fresh workspace and copied fixtures in `<workdir>`, step runner printing `step <name>: ok|FAIL <detail>`, the source fixtures hashed before and after the run (must match, FR-006), a send counter on every scripted provider and no real provider object constructed (SC-003, by construction), final `rp178_journey_check: OK` or `rp178_journey_check plant P: OK`
- [ ] T003 [US1] Step offer: `OnlineOfferPolicy` snapshot, `accept`, then `withdraw(before)`; expect the mode and choice equal to the snapshot (include/midigenesis/ai/online_offer.h:79-109); plant P1
- [ ] T004 [US1] Step markers: `readSmf` (include/midigenesis/midi/smf.h:52) of the MG-830 fixture with section markers and a key change at bar 5; expect names, bars and both keys; plant P2
- [ ] T005 [US1] Step locks: two tracks named Piano, lock the second by id (include/midigenesis/core/region_locks.h:50-59); expect an edit of the second refused, of the first accepted; plant P3
- [ ] T006 [US1] Step validate: run `<ws>` and `<ws_mcp>` validate on one plan from tests/r6/mgl_parity/corpus as tests/r6/mgl_parity/parity_check.cpp does; expect equal ok and (code, severity, line) sets; a missing executable fails the step (FR-008); plant P4
- [ ] T007 [US1] Step cancel: scripted slow provider as in tests/r6/provider_cancel/cancel_is_per_request_check.cpp; cancel request 1, expect request 2 sent and answered; plant P5
- [ ] T008 [US1] Step spend: scripted priced provider and session cost limit as in tests/r6/spend_safety/role_request_journalled_check.cpp; expect the over-limit request refused before send and an intent record for each sent request; plant P6
- [ ] T009 [US1] Step promote: draft from the session, person edits the first Piano on main, `promoteDraft` (include/midigenesis/orchestration/collaborative_mode.h:103) keeps the main edit; approval author "offline engine" as in tests/r6/drafts_provenance/approval_provenance_check.cpp; then assert the locked second Piano is byte-identical to its state after step 3 (FR-003); plant P7

## Phase 3: Registration

- [ ] T010 Register in tests/mcp/CMakeLists.txt beside unit.r6_mcp_validate_matches_cli (lines 165-181), inside `if(TARGET midigenesis_ws_mcp AND TARGET midigenesis_ws)`: `mg_test_program(mg_core_tests rp178_journey_check r6/rp178_journey/rp178_journey_check.cpp)` linked to mg_core; `add_test(NAME backlog.r8_448.ac01 COMMAND mg_core_tests rp178_journey_check $<TARGET_FILE:midigenesis_ws_mcp> $<TARGET_FILE:midigenesis_ws> ${CMAKE_CURRENT_BINARY_DIR}/r8_448)` with `PASS_REGULAR_EXPRESSION "rp178_journey_check: OK"`, TIMEOUT 300 and the MG-831 ENVIRONMENT settings (tests/mcp/CMakeLists.txt:177-181)
- [ ] T011 Register `backlog.r8_448.ac01_plants`: a CMake script (tests/r6/rp178_journey/plants.cmake) that runs the check once per P1..P7 with `--plant` and requires each `plant P: OK` line; RUN_SERIAL not needed (own workdir per plant)
- [ ] T012 Add a core-step-dropped-tests.tsv row only if the gate core filter drops the new tests; run the feature regex through the test token

## Dependencies

T001 -> T002 -> T003..T009 (in order; they share state) -> T010 -> T011 -> T012.

## Implementation Strategy

Split proposal (spec Notes): MG-2721a = T001-T006 + registration with steps 1-4; MG-2721b = T007-T009 + plants P5-P7;
MG-2721-gui = studio-window split covering the not-detected sentence and the composer cancel, cost panel and promote
dialog in one gui journey through the existing gui.r6_* harness.

## Written on 2026-12-31: T001 to T011, not built and not run

Nothing is ticked: the check passes `cl /Zs` only. What differs from the texts above:

- The step validate compares `midigenesis mgl validate --json` with the tool of `midigenesis_ws_mcp`. `midigenesis_ws` has no command
  that checks a plan, also not in MG-831's own test; it makes the workspace that the MCP host serves. The check's arguments are
  therefore `WS_MCP WS CLI CORPUS WORK [--plant P]`.
- The song of the journey is the imported MIDI file itself: two markers, a key change at bar 5 and two parts named Piano. The later
  steps lock, edit, promote and approve in that song, and the requests of the steps cancel, spend and promote are recorded in it.
- A plant only counts when its step fails for the expected reason (kPlants in the check), not for any failure. The plants leave out or
  change the call that the feature brought; no result is turned round. P5 takes back nothing at the provider, P6 sets no limit.
- `ac01_plants` also runs the check with a program that doesn't exist (FR-008).
- T012: no row in core-step-dropped-tests.tsv, because the Qt-free build doesn't register these tests (no `midigenesis_ws`).
- That nothing goes out is by construction (ruling 587): the check makes scripted providers only. It doesn't watch the network.

- After the independent read (reads-night-2.md, section 32): a request counts as recorded before it goes out only when the song holds
  exactly one row that is new since the request before, marked as going out; the locked Piano is compared by value and by the bytes
  of its JSON; the spec says that "no connection" is by construction.
- Linking, by reading: every class used lies in src/ai, src/orchestration, src/workspace, src/mgl, src/midi or src/core, which
  `mg_core` holds as a whole (src/CMakeLists.txt), or in a header of the tests.

- [ ] T013 Build and run `^backlog\.r8_448\.ac01(_plants)?$` and the predecessors' tests; both have to be green before T001-T012 are read.
- [ ] T014 After the owner's yes: the two red runs on the product (ruling 585). planted-2721-p1.patch: `withdraw` answers ok and restores
  nothing (MG-828 taken back) → the step offer fails. planted-2721-p3.patch: a locked track is looked up by name (MG-829 taken back)
  → the step locks fails.
