# Tasks: Explain each provider failure against a saved status feed (MG-1323)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/outage-explain.md
**Targeted test regex** (after the final `git merge main`, through the test token):
`^(backlog\.cap_0037\.ac0[12]_.*|backlog\.cap_0065\.ac01_.*|governance\.(interface_index|r6_test_honesty))$`
**Prerequisite**: MG-1351 merged (tools/evidence/provider_outage.h with `readWire`, `readFeed`, `parseUtc`, `decide`).
**Operator only, never an agent**: paid lanes, saving a real status feed, decisions taken from the view.

## Phase 1: Setup

- [ ] T001 Write specs/1323-mg-1323-privacy-provider-experiment-runner-mg-evidence-operator-inte/RESUME.md (stage, open tasks) and confirm tools/evidence/provider_outage.h exists on the merged main; if not, stop and report "waits on MG-1351"

## Phase 2: Foundational

- [ ] T002 Append `Command outageExplainCommand(); // MG-1323` to tools/evidence/commands.h, `all.push_back(outageExplainCommand());` to builtinCommands() in tools/evidence/commands.cpp, and `outage_explain.cpp` (comment `# MG-1323: outage-explain`) to the mg_evidence_lib sources in tools/evidence/CMakeLists.txt (shared lists, append only)
- [ ] T003 Create tools/evidence/outage_explain.cpp (namespace `mgevidence`, header comment citing MG-1323 and MG-1351 as the rule owner) with options `wire` (repeatable), `status-feed`, `mock`, flag `json`; usage per contracts/outage-explain.md (exit 2); read every input only through `outage::readWire` and `outage::readFeed` so refusals and exit codes (3, 7 `evidence.outage.*`) are the shared rule's

## Phase 3: User Story 1 - see each failure attributed (P1)

**Goal**: one attribution per failure by FR-009's order. **Independent test**: `backlog.cap_0037.ac01_attribute_failures_to_status_feed`.

- [ ] T004 [US1] In tools/evidence/outage_explain.cpp implement the row builder per research R2 / spec FR-009, first match wins: before sending → `unrelated`/`not_sent`; kind not in {overloaded, server_error, timeout, network} → `unrelated`/`kind:<kind>`; confirmed incident span (inclusive; null end = open) holds the time → `incident`/id (confirmed beats unconfirmed); unconfirmed covers → `ambiguous`/`unconfirmed:<id>`; no feed → `ambiguous`/`no_feed`; feed `saved_utc` strictly before the time → `ambiguous`/`feed_older`; else `unrelated`/`no_incident`; `counted` = provider-side kind and sent; answered requests counted only in the summary
- [ ] T005 [US1] In tools/evidence/outage_explain.cpp build `incidents[]` ({id, confirmed, start_utc, end_utc, covers: positions of rows attributed to it, possibly empty}), call `outage::decide` on the same sequence and feed, and print text lines per contracts/outage-explain.md or `--json` `mg.evidence.outage_explain/1` (fields of data-model.md; verdict object unchanged; compact canonical JSON, LF); no prompt, request id, path or credential in output
- [ ] T006 [US1] Create tests/evidence/outage_explain/explain.cmake (first line `cmake_minimum_required(VERSION 3.25)`; `-DEXE -DWORK -DMODE`) planting wire logs in the client's dispatch/result line format and `mg.evidence.status_feed/1` feeds; MODE attribute: two overloaded failures in a confirmed incident (both `incident`, verdict `status_incident`); server_error in an unconfirmed incident (`ambiguous` `unconfirmed:<id>`, no outage with note); timeout after `saved_utc` with no open incident (`feed_older`); an open confirmed incident and a failure after `saved_utc` (`incident`); rate_limited, invalid_request and refusal (`unrelated` `kind:...`); failed before sending (`not_sent`); provider-side failure with no covering incident (`no_incident`, counted); no feed (`no_feed`); feed of another provider → exit 7 `evidence.outage.feed_provider`; print `outage explain: OK` only when all met
- [ ] T007 [US1] Register `backlog.cap_0037.ac01_attribute_failures_to_status_feed` in tests/evidence/CMakeLists.txt (`${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_evidence>" "-DWORK=${CMAKE_BINARY_DIR}/evidence/cap_0037_ac01" -DMODE=attribute -P ${CMAKE_CURRENT_SOURCE_DIR}/outage_explain/explain.cmake`, LABELS evidence, TIMEOUT 300, PASS_REGULAR_EXPRESSION "outage explain: OK"), comment naming MG-1323 (CAP-0037)

## Phase 4: User Story 2 - one 429 never reads as an outage (P1)

**Goal**: the planted fault fails. **Independent test**: `backlog.cap_0037.ac02_one_429_never_outage`.

- [ ] T008 [US2] Add MODE one429 to tests/evidence/outage_explain/explain.cmake: lane (a) one `rate_limited` result (http 429), no feed; lane (b) the same 429 inside a confirmed open incident; both must give `no_outage`, consecutive 0, the row `unrelated` `kind:rate_limited`, and in (b) the incident with `covers` empty; register `backlog.cap_0037.ac02_one_429_never_outage` in tests/evidence/CMakeLists.txt like T007 with `-DMODE=one429` and WORK `.../cap_0037_ac02`

## Phase 5: User Story 3 - view and verdict never disagree (P2)

**Goal**: exit 5 on a disagreement. **Independent test**: re-checked inside both tests.

- [ ] T009 [US3] In tools/evidence/outage_explain.cpp add the agreement check of research R3 (status_incident: the latest counted row is attributed that incident; consecutive_failures: no answered request (kept by position from the read sequence, not only the failure rows) lies between the positions of the last three counted rows; no outage: the latest counted row is not `incident` and no three counted rows in a row) → exit 5 `evidence.outage.disagree`; in explain.cmake assert every planted lane's `verdict` equals `mg_evidence provider-outage --json` on the same inputs (SC-003)

## Phase 6: Polish

- [ ] T010 Add both test names to tests/governance/gate_core_step/core-step-dropped-tests.tsv and reviewed entries to tests/r6/end_user_paths/honesty-reasons.json (planted inputs, no provider)
- [ ] T011 In explain.cmake scan tools/evidence/outage_explain.cpp (passed as `-DTOOLSRC`) for `proc.h`, network headers, `std::system` and process launch and fail if found (FR-007, SC-004)
- [ ] T012 Run `mg_evidence`'s interface index check (`governance.interface_index`, MODE=check) and regenerate only if it reports the new schema `mg.evidence.outage_explain/1`
- [ ] T013 Build `--target mg_evidence` through the build token and run the targeted regex above through the test token; report per test; commit

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006/T007 → T008 → T009 → T010..T013. US2 and US3 reuse US1's command; MG-1351 first.

## Parallel

T006 (script) and T010 (lists) touch different files and may run in parallel after T005.

## Strategy

MVP = US1 + US2 (both P1, the acceptance). US3 is a guard added in the same branch.

## Phase 7: Convergence

- [ ] T014 Build MG-1351's provider_outage reader and rule first, or record that MG-1323 waits for it, per plan: Primary Dependencies (missing)
- [ ] T015 Implement `mg_evidence outage-explain` and register backlog.cap_0037.ac01 and .ac02 in the gate per FR-001..FR-009 and SC-001..SC-004 (missing)

## Gate 4c review (2026-12-25)

- T001-T015 stay open: not implemented (converge.md outcome gaps; waits on MG-1351's reader).
