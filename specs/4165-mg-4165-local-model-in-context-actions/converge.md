# Converge: MG-4165 (speckit-converge, 2026-12-23, slot 7, after the slot's targeted runs)

Outcome: tasks appended (Phase 8: T013, a record task: the probe's result in research.md R2, then T001 and T005
ticked); no code gap. Checked 9 FR (FR-001..008 with FR-004a), 5 SC, 7 acceptance scenarios (US1 AC1-2, US2 AC1-2,
US3 AC1-2, US4 AC1), 3 edge cases, the plan's touch-points and constitution I-VII. Judged by reading the code of
combo/slot7-r2 (fix/mg-4165-local-context for these files); no script. Evidence: the slot's targeted run (t2) with the
corrected stand-in of the MG-4048 test (c88d9f068a): backlog.mg4165.probe_local_binding, ac01_local_route_offered,
ac02_no_paid_route, ac03_reason_shown and ac04_local_only pass, with backlog.mg4048.*; the planted fault, one plant build of 2026-12-23 in slot 7 (patch C:/GIT/MidiGenesis-tmp/spec-handover/slot7-plants-r7-all.patch, results and logs in C:/GIT/MidiGenesis-tmp/spec-handover/slot7-plants-r7-run/plants.txt and plants-<switch>.log; the sources were restored afterwards and `git grep MG_PLANT_ -- src include` finds nothing): MG_PLANT_MG4165 fails 3 of 5 backlog.mg4165 tests.

| Item | Met by (code / test) | Evidence | Gap |
|------|----------------------|----------|-----|
| FR-001 | src/gui/ai_connection.cpp:487-500 `bindContextActions`: the route of the chosen provider (`peek`), the local one included | `localRouteOffered`: route 1 "Connected model: test/mock-local-27b" in Regenerate, Vary and Revise; probe: providerAvailable=1 | none |
| FR-002 | the candidate is stored before it is shown, naming the route's profile (MG-4048's hand-over, ai_connection.cpp:481) | `localRouteOffered`: one inbox candidate per action, its profile passes the profile-id check and equals the local profile | none |
| FR-003 | `peek`/`route` build only the chosen provider; `contextReply` sends only through it (research R4) | `noPaidRoute`: with a Claude key stored, no Claude adapter is built and nothing is sent to it | none |
| FR-004 | the action ends with the failure (no switch): context_action_dialog.cpp:197 path | `noPaidRoute`: the failed local answer ends the action with its reason, nothing is resent; the offline engine runs only when chosen, marked offline, with no provider profile | none |
| FR-004a | only the chosen provider's route is built (ai_connection.cpp:490) | by reading (no test has Claude chosen with a running local model) | none |
| FR-005 | ai_connection.cpp:491-492 (the reason carried); src/gui/context_action_dialog.cpp:254-261 (route item "Connected model (none: <reason>)", status "No model can be used: <reason>. ...") | `reasonShown`: no model connected; a local provider without a model id | none |
| FR-006 | the network mode's local-only rule in the provider chain | `localOnly`: every adapter built is the local one on the loopback stand-in | none |
| FR-007 | the Claude branch of `bindContextActions` is unchanged | test_ai_connection_e2e, test_ai_connection_wiring pass | none |
| FR-008 | tests/gui/test_mg4165_local_context_actions.cpp: the studio window offscreen, the start screen's local connection, a labelled stand-in | the five slots | none |
| SC-001..004 | as FR-001/002, FR-003, FR-005, FR-006 | ac01, ac02, ac03, ac04 | none |
| SC-005 | MG_PLANT_MG4165: the binding offers a route only when Claude is the chosen provider | MG_PLANT_MG4165: ac01_local_route_offered, ac02_no_paid_route and ac04_local_only fail | none |
| US1-US4 | as above | the slots named there | none |
| Edge: provider switched while the window is open | the binding runs again on `configurationChanged` | by reading | none |
| Edge: local model on another computer | consent and network rules of the chain, unchanged | by reading | none |
| Edge: locks, stale version | refused as today (the hand-over's checks) | MG-4048 tests | none |
| T001, T005 (probe, cause) | the probe ran; the cause was the MG-4048 test's stand-in, not the product | probe line in the t2 log | record missing in research.md R2: T013 |
| Constitution II (no silent fallback or switch, no resend) | FR-003, FR-004 | ac02 | none |


## Round 3 (reader K, C:/GIT/MidiGenesis-tmp/rechecks/round3-read-k.md), at combo/slot7-r2

Results are filled in from the round-3 run (logs in C:/GIT/MidiGenesis-tmp/spec6-logs/slot7/round3/: targeted-clean.log, neighbours-clean.log, plant-<switch>.log, plants.txt). Run 2026-12-23 on combo/slot7-r2 b96424f2be: clean build rc=0, targeted 79 of 79, neighbours 66 of 66, five plants each red only where expected, restored build rc=0, `git grep MG_PLANT_` rc=1.

| Point | Met by (code / test) | Evidence | Result |
|---|---|---|---|
| US3/AC1 (how to connect a model) | src/gui/ai_connection.cpp:333 (peek gives route's sentence: Compose with AI or File > Connect AI...) | reasonShown asserts "Connect AI" in the route item and the status line (tests/gui/test_mg4165_local_context_actions.cpp:364-365) | pass: ac03_reason_shown passed (targeted-clean.log) |
| FR-005 as built | spec.md FR-005, US3 and contracts/context-route.md row 3: an unreachable local server is not checked before sending; the reason comes with the failed request (MG-4048: not resent) | text | done (T015) |
| SC-005 plant for the reason text | MG_PLANT_MG4165_REASON (slot7-plants-r3-all.patch): peek() gives the short text | reasonShown red expected | pass: MG_PLANT_MG4165_REASON fails only ac03_reason_shown (the route item lacks "Connect AI") (plants.txt) |
