# Tasks: Channel allocation at export (MG-3582)

**Input**: spec.md, plan.md, data-model.md, contracts/channel-plan.md
**Tests**: written and compiled, not run (BUILD-1000). A task that would run a test says "run deferred to the final test run".

## Phase 1: Setup

- [x] T001 Add section MG-3582 to the header comment of tests/core_standalone/lanes_check.cpp

## Phase 2: Foundational

- [x] T002 Add `int sourcePort = -1; int sourceChannel = -1;` ("a route is both or neither") to `Track` after `group` in include/midigenesis/core/score.h
- [x] T003 Write `"source": {"port", "channel"}` only when both are set, and read it requiring both with port >= 0 and channel 0..15 (else `schema.range`) in src/core/score.cpp; list "source" as a changed field in src/workspace/version_diff.cpp
- [x] T004 Declare `ChannelPlanOptions {maxPorts = 1, replaySourceRoutes = false}`, `LaneRoute {lane, index, port, channel, shared, replayed}`, `ChannelPlan {routes, ports, shares}`, `planChannels` and `portSongs` in include/midigenesis/export/channel_plan.h (namespace mg::exporter)

## Phase 3: User Story 1 - 32 lanes without hidden clashes (P1)

- [x] T005 [US1] Implement placement in src/export/channel_plan.cpp: drums/percussion only channel 9, others 0..15 without 9; per port (a) document channel free, (b) first free, (c) document channel compatible, (d) first compatible; else next port (up to 32); refuse `export.channels.needs_ports` ("the lanes need <n> ports (or files) to keep their sound apart; <m> are allowed; first lane that did not fit: <label>") and `export.channels.invalid` for a document channel outside 0..15
- [x] T006 [US1] Implement `portSongs` in src/export/channel_plan.cpp: one copy per port with only its lanes in song order and the planned channels
- [x] T007 [US1] lanes_check: 30 independent melodic lanes fit 2 ports (15 each, no channel 9, no share); 32 refused with 2 ports ("need 3 ports"), accepted with 3 (15, 15, 2); portSongs keep IDs, names, locks and order; the written SMF of each port song carries exactly the planned channels (written, not run; run deferred to the final test run)

## Phase 4: User Story 2 - sharing only when safe (P1)

- [x] T008 [US2] Compatibility in src/export/channel_plan.cpp: same program, equal control lists, no same-key overlap (sounding end = start + max(duration, 1)); share lines "'<a>' and '<b>' share port <p+1> channel <c+1>"
- [x] T009 [US2] lanes_check: 17 lanes with 16/17 copies of 1/2 share on 1 port with two share lines; a bend on lane 16 or an overlapping same-key note on lane 17 makes 1 port refused (written, not run; run deferred to the final test run)

## Phase 5: User Story 3 - today's songs keep their channels (P1)

- [x] T010 [US3] lanes_check: drums on 9 plus 15 melodic distinct document channels keep every channel on 1 port with no share; a compatible repeated document channel is shared as written (written, not run; run deferred to the final test run)

## Phase 6: User Story 4 - exact replay (P2)

- [x] T011 [US4] Replay in src/export/channel_plan.cpp: lanes with a source route placed first, exactly, port count grows to fit; the others placed around them
- [x] T012 [US4] lanes_check: replayed routes kept exactly (including an incompatible share); a source port above the allowed ports refused; JSON save/reopen keeps routes; a song without routes has no "source" key; half a route in JSON refused with schema.range (written, not run; run deferred to the final test run)

## Phase 7: Polish

- [x] T013 Compile mg_core and lanes_check (--target, build token) with the group
- [x] T014 Run core.lanes (run deferred to the final test run) _[ran: core.lanes Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_
- [x] T015 Tell the lead: wiring a port option into `midigenesis export`, the studio export and MCP export is for the integration lane (in the group report)

## Dependencies

T002-T004 first. US1 needs T008's compatibility only for shares (written together in one file). US4 after US1.

## Parallel

T003 (score.cpp, version_diff.cpp) and T005-T008 (channel_plan.cpp) touch different files.

## Strategy

MVP: US1 + US2 (safe single- or multi-port export). US4 for parity replay.
