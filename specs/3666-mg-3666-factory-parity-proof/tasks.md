# Tasks: Song factory parity proof against the 400 (MG-3666)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/factory-parity.md
**Gate**: implementation (T003 onward) starts only when MG-3656 is on proto/1217.

## Phase 1: Setup

- [x] T001 Synthetic catalogue built by tests/cli/factory_parity.cmake from the dev-fixture charts: status.tsv with planted agree, differ, override, import and missing rows; overrides.tsv; harness-reason map reasons.json
- [x] T002 [P] Fake 200-cell plan and expected record written by tests/cli/factory_parity.cmake (reply kinds per cell; counts)

## Phase 2: Foundational

- [x] T003 Declare ParityOptions, parity() and statusRows() in include/midigenesis/orchestration/factory_parity.h

## Phase 3: User Story 1 - re-judge the 400 (P1)

- [x] T004 [US1] Status reading by header (number, state, reasons, folder; `factory.parity_status_column`) in src/orchestration/factory_parity.cpp
- [x] T005 [US1] Re-judge each chart through postReply (kind rebuild, judge-400) into scratch folders under the run folder; compare outcomes, overrides, imports, missing; MIDI digest in src/orchestration/factory_parity.cpp
- [x] T006 [US1] Totals, sorted rows, body sha256, out-path refusals (`factory.parity_out_path`) in src/orchestration/factory_parity.cpp
- [x] T007 [US1] `midigenesis factory parity` in src/cli/factory_post_cli.cpp (usage, exit 0/5/2/3)
- [x] T008 [US1] tests/cli/factory_parity.cmake part 1: planted rows reported exactly, repeat byte-identical, refusals (one test `cli.factory_parity`)

## Phase 4: User Story 2 and 3 - 200 fake cells, no real calls (P1)

- [x] T009 [US2] tests/cli/factory_parity.cmake part 2: plan 200 cells, run the MG-3656 runner on the scripted mock route at 12 jobs, run again after the spend stop, compare the record with the expected record (one test `cli.factory_parity`)
- [x] T010 [US2] `--fake-run RECORD` in factory parity: read the runner's record into `fake_run` with differences
- [x] T011 [US3] Refusal case: an API-key variable set or a non-fake claude refuses; report shows backend fake and real_calls 0

## Phase 5: Polish

- [x] T012 [P] docs/cli/README.md: command and report
- [x] T013 Build Release; run `^cli\.factory_parity$|^core\.factory_|^cli\.factory_`
- [x] T014 Operator proof on the 400 (outside CTest): report hash into the ledger evidence

## Dependencies

T001/T002 → T003 → T004 → T005 → T006 → T007/T008; T009 → T010 → T011 (after MG-3656); T012 any time; T013 then T014.
MVP: US1 (T001-T008).

## Converge (17 Dec)

Assessed against FR-001..FR-010 and SC-001..SC-004: every requirement has code and a check in `cli.factory_parity`
(part 1: agree, differ, override, import and missing rows planted, MIDI equal, credit-only, conductor-only and real MIDI
differences, byte-identical repeat, out-path and status-column refusals; part 2: 200 cells on the scripted mock route
at 12 jobs with line-end, repeat and cut-line joins, an empty second turn, model refusals, timeouts, a malformed reply,
an unresolved seam and a spend stop, then a resume; counts equal the expected record, 0 real records; an API-key
variable refuses the proof). No unbuilt work remains.

T014 operator proof (outside CTest, read only on the MidiGenesis-out song folders, report under MidiGenesis-tmp
f-programme/parity400, judge-400): funk 199 agree and 1 differ, industrial 193 agree and 7 differ, nothing missing; every
difference is a song delivered by the harness that today's post-step holds (funk 073 range; industrial 007, 111, 143,
174 bend reset; 019, 173 silence; 067 check error). MIDI: funk 200 of 200 equal apart from the harness credit line;
industrial 17 equal, 182 with equal note tracks and a conductor written by the 12-12 build (no key signature), 1 whose
notes differ (067). Report body sha256 e9011d1d9b573a12a35b2ac54a2d2658dc721b3bd623107a3be9b55ac30a0a31, repeated
byte-identically. The eight differences go to the lead as findings, not fixes in this feature.


T013 (17 Dec, after merging proto 99c8d4c5c): full Release build clean; product guards 2315 of 2323 pass, and the eight
failures are three fixed on this branch (both studio action audits: `factory parity` mapped; core.unspecified_order:
review rows for the factory judge sorts) plus five that come from proto (test_credentials, test_provider_settings on
api_verb_route.h, docs.jargon_check on the MG-3674 TAKE line, ux.capability_map and its negative on the AI new-song
window); the targeted rerun of 32 factory, edit-trace, audit and governance tests passes.

## Phase 6: Convergence

- [x] T015 Write each re-judge's scratch record as mg.factory.song/2 (route none, purpose conformance, mock true, no api or cli block, build.binary_sha256 from the report, build.gated false, protocol_sha256 null) in src/orchestration/factory_parity.cpp per amendment 003 FR-E1, FR-E2 (missing)
- [x] T016 Pass the program sha256 into the re-judge and write the version 1 record when it is unknown per amendment 003 FR-E3 (missing)
- [x] T017 tests/cli/factory_parity.cmake: read row 001's scratch record and check schema, route, purpose, no api or cli, gated false, binary_sha256 equal to the report's, protocol_sha256 null per amendment 003 Acceptance, FR-E4 (missing)

Phase 6 (18 Dec, on proto b286589a5): Release build clean; `^cli\.factory_|^core\.factory_` 32 of 32 pass, `cli.factory_parity` with the amendment 003 checks.
