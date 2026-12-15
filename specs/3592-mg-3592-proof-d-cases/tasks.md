# Tasks: Proof D acceptance (24 captured cases, 4 live sends) (MG-3592)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/proof-d.md, quickstart.md
**Tests**: requested (SC-001..SC-005); beside the code; targeted tests only (Release). No live send is part of any task:
the live part is a protocol the person runs after the PM GO.

## Phase 1: Setup

- [x] T001 Register `core.proof_d_cases` (tests/core), `test_proof_d_cases` (tests/gui, offscreen, TIMEOUT 300) and `cli.proof_d_record` (tests/cli); add src/cli/studio/studio_proof_d.cpp to the studio CLI sources; re-run `cmake --preset`

## Phase 2: Foundational

- [x] T002 Extend tests/tools/fake_claude_cli.cpp with case mode: `MG_FAKE_CLAUDE_CASE=<case dir>` serves reply.txt and refuses (non-zero exit, `fake.case_mismatch`) a request whose embedded case id differs from the folder name
- [x] T003 Case loader shared by both halves in tests/core_standalone/proof_d_case.h: reads case.json fields `id`, `verb` (create|ask|section_edit|global_change), `kind` (success|refusal|ambiguity|cancel|stale|other), `fixture`, `selection`, `sentence`, `steps`, `expected_outcome`, `expected_delta` (`versions_added`, `score_hash_before`, `score_hash_after`, `candidates_added`), plus reply.txt and expected_request.txt (LF, byte compare, first differing line printed)
- [x] T004 Zero-call guard in tests/core_standalone/proof_d_case.h: pass the fake by absolute path, remove any `claude` from the test PATH, count program starts through the provider start hook; any start other than the fake fails the run (FR-003)

## Phase 3: User Story 1 - 24 captured cases pass offline (P1)

- [x] T005 [P] [US1] Write the six Create cases tests/fixtures/proof_d/cases/c-01..c-06 (success, refusal no-op decline, ambiguity, cancel, stale per FR-011, other) on the MG-3589 synthetic song tests/fixtures/ai_verbs/industrial-small.mgchart
- [x] T006 [P] [US1] Write the six Ask cases a-01..a-06 (success, refusal, ambiguity, cancel, stale marks "based on an older version", question about a locked lane); every delta empty
- [x] T007 [P] [US1] Write the six Section edit cases s-01..s-06 (success, lock violation refusal, ambiguity, cancel, stale, scope leak refused)
- [x] T008 [P] [US1] Write the six Global change cases g-01..g-06 (success, refusal, ambiguity, cancel, stale, scope leak attempt refused)
- [x] T009 [US1] tests/core_standalone/proof_d_cases_check.cpp (Qt-free, no program start): build each case's request with the verb layer (MG-3589) and compare it byte for byte with expected_request.txt, then feed reply.txt directly to the verb reply reader and CandidateFlow (MG-3590) and compare outcome and delta; print the result lines and `proof_d: 24/24 cases, round_trip: 2/2` (the zero-call proof belongs to T010)
- [x] T010 [US1] tests/gui/test_proof_d_cases.cpp: the same cases end to end through the verb panel, preview and the studio CLI route started on the fake claude in case mode (cancel, edit-before-apply and answer-question steps from `steps`), with the T004 guard; summary line `proof_d: 24/24 cases, round_trip: 2/2, real_calls: 0`

## Phase 4: User Story 2 - Four live sends (P1, protocol and record only)

- [x] T011 [US2] `studio proof-d record --project <dir> --run <id> [--out out/proof-d]` in src/cli/studio/studio_proof_d.cpp: reads the provider audit (mg.claude_cli.cell_record/1), candidate records (mg.candidate/2) and MG-3588's proof budget record (refuses `proofd.no_budget` when missing), writes out/proof-d/<id>/record.json with the live record rows of data-model.md, prints the summary table; marks any send whose sent-text hash differs from its preview hash (SC-003) and any delta outside the bound scope (SC-004); refuses `proofd.no_audit`; reports `proofd.over_cap` when the budget shows more than 4 D sends or more than 24 in total; lists reading source and age per send; never copies replies, transcripts, credentials, key or request-log files
- [x] T012 [P] [US2] tests/cli/test_proof_d_record.cpp on a synthetic audit: rows, counts, over-cap report, a stop rule row, no reply text in the output
- [x] T013 [US2] Write specs/3592-mg-3592-proof-d-cases/protocol.md: preconditions (24/24 and 2/2 offline, pinned gate green, PM GO recorded, consent), the four sentences recorded verbatim by the PM or owner, who sends (the owner in Studio, or a person the owner names later, after the captured checks with the same preview and consent; owner decision 91, relayed by the PM: "yes approve all as recommended"), the proof run set to D in the AI settings (MG-3588 FR-018), per-send steps in the studio GUI (fresh readings with source and age, preview, send, Apply or Discard; readings invalid after each send), stop rules (scope leak, unknown auth or usage, weekly >= 79% or stricter, five-hour >= 95% pause, 95% is the default, configurable or set lower, per owner decision 91), no retry or fallback, 429 or spend refusal stops, a started send counts even if cancelled, D's share of 4 in the durable 24-send budget (never reset), and the record step; state that Codex's genre cause check is outside D

## Phase 5: User Story 3 - Proof A round trip (P2)

- [x] T014 [P] [US3] Cases ra-035 and ra-002 (industrial 035, funk 002 from the proof A fixtures, read-only): open, reopen, re-export (canonical hash equals the delivered MIDI), one occurrence-local Section edit with a captured reply, siblings and boundary unchanged, save, reopen, undo, base hash restored; run in T009 and T010 after the 24

## Phase 6: Polish

- [x] T015 Audit rows in tests/test-audit.tsv; targeted tests of quickstart plus `^(governance|docs)\.` and the touched core, gui, cli areas

## Dependencies

MG-3588..3591 implemented first. T001 → T002..T004 → US1 and US3; T011 → T012; T013 independent.

## Parallel examples

T005..T008 (separate case folders), T012, T014.

## Implementation strategy

MVP: T002..T009 (core half with 24 cases). Then the GUI half, record command, protocol and round trip.

## Phase 7: Convergence

- [ ] T016 Refuse Apply of a Create result with `candidate.stale` when the open song changed after the preview (src/gui/ai_verb_panel.cpp); case c-05 expects candidate.stale in both halves per FR-011 (contradicts)
- [ ] T017 Mark an Ask answer "based on an older version" when the song changed after the preview, nothing written (src/gui/ai_verb_panel.cpp); case a-05 changes the song during the answer per FR-011 (partial)
