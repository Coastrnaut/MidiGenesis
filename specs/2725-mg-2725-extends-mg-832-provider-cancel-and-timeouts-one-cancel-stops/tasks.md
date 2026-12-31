# Tasks: Cancel aftermath - round changes shown, uncertain calls verified, mute answered (MG-2725)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cancel-aftermath.md

**Test regex (targeted run)**: `^(backlog\.r8_452\.ac0[1-3]|cli\.r8_452_budget_verify|core\.(durable_critique_standalone|r6_cancel_is_per_request|r6_role_late_answer_kept|provider_budget_standalone)|governance\.(interface_index|r6_test_honesty))$`

## Phase 1: Setup

- [X] T001 Write RESUME.md (stage, open tasks) in specs/2725-mg-2725-extends-mg-832-provider-cancel-and-timeouts-one-cancel-stops/RESUME.md
- [X] T002 Create the check program skeleton tests/core_standalone/cancel_aftermath_check.cpp (argument ac01|ac02|ac03, prints "cancel_aftermath_check: OK"; memory store and scripted providers only) and register `backlog.r8_452.ac01..ac03` in tests/privacy_provider.cmake (PASS_REGULAR_EXPRESSION "cancel_aftermath_check: OK", TIMEOUT 300)

## Phase 2: Foundational

- [X] T003 Declare `RoundNoteChange`, `RoundNoteDiff`, `RoundRenderedChange` and the optional `CritiqueRoundRecord` members `revisionCount`, `noteDiff`, `renderedChange` (with contract comments: "changes <= 64 in MG-498 order, cut when more; counts equal notesAdded/notesRemoved/notesModified"; "error = orch.critique.render => hashes empty, changed false") in include/midigenesis/orchestration/durable_critique.h
- [X] T004 Declare `VerifyReport` and `ProviderBudgetLedger::verifyUncertain(std::string_view sessionLabel, const Actor& actor)` with its contract comment (one write transaction, sends nothing, idempotent, only uncertain attempts change; errors ws.budget.no_session, ws.store.read_only, ws.store.*) in include/midigenesis/workspace/provider_budget.h

## Phase 3: User Story 1 - see what each critique round changed (P1)

**Independent test**: `backlog.r8_452.ac01`

- [X] T005 [US1] In src/orchestration/durable_critique.cpp `DurableCritiqueLoop::run` (record built near lines 348-413): compute the evaluated revision (kept: `*next`; rolled back: a copy of `current` with `ir.transaction` applied, empty diff when it does not apply), set `revisionCount` = kept rounds including this one, `noteDiff` from `orch::diffNotes` (include/midigenesis/orchestration/candidate_note_diff.h) cut at 64, `renderedChange` from `sha256Hex(writeSmf(compositionToSmf(score)))` (include/midigenesis/midi/smf.h, include/midigenesis/core/project.h) of before and evaluated versions
- [X] T006 [US1] In src/orchestration/durable_critique.cpp `critiqueRoundToJson`/`critiqueRoundFromJson` (line 156 on): write `revision_count`, `note_diff`, `rendered_change` only when present; read them as optional; leave the replay check (lines 296-313) comparing only patch and `revision_after`
- [X] T007 [US1] Cases in tests/core_standalone/cancel_aftermath_check.cpp (`ac01`): planted 3-round offline loop (rounds 1 and 3 kept) gives revision counts 1, 1, 2; note diffs equal independent MG-498 diffs; fingerprints equal independently exported MIDI hashes; a velocity-only change renders "changed"; a planted MG-374-era record (fields stripped) reads, resumes and keeps its bytes; a loop cancelled in a round writes no record for that round; planted fault (fields not written) fails

## Phase 4: User Story 2 - uncertain call checked against stored proof (P1)

**Independent test**: `backlog.r8_452.ac02`, `cli.r8_452_budget_verify`

- [X] T008 [US2] Implement `verifyUncertain` in src/workspace/provider_budget.cpp: one write transaction; for each `Uncertain` attempt of the session find the journal entry whose `providerAttempt` names it (src/workspace/request_journal.cpp `linkedProviderAttempt` near line 358 shows the link); committed receipt -> `Completed` with the journal `AttemptRecord.usage` (unknown cost -> charged at reservation); journal attempt at `intent` -> `FailedUnsent` (charge released); otherwise held; one `budget.attempt_reconciled` event per change with payload `{"from","to","proof","journal_attempt","actor"}`; `settle()` unchanged (still `ws.budget.state` for settled attempts)
- [X] T009 [US2] Cases in tests/core_standalone/cancel_aftermath_check.cpp (`ac02`): planted ledger and journal with three uncertain calls (receipt, never dispatched, no proof) plus completed and cancelled attempts; verdicts as in contracts/cancel-aftermath.md §2; scripted provider send count 0; second run writes 0 events; unlinked receipt is not proof; read-only store refused; MG-832 cancelled-in-flight call stays unsent when a new request goes out (tests/r6/provider_cancel/slow_provider.h); mock attempt stays labelled mock; planted fault (reconcile without proof) fails
- [X] T010 [US2] New row `budget verify --project <dir> --session <label> [--json]` (write class, person action, prints reconciled and held, `"sent": 0`) in src/cli/studio/studio_provider.cpp next to the `budget show|check|set` rows (near line 920)
- [X] T011 [US2] CLI test tests/cli/studio/budget_verify/ (`cli.r8_452_budget_verify`) on a planted workspace with mock attempts only, registered in tests/cli/CMakeLists.txt

## Phase 5: User Story 3 - mute during generation answered at once (P2)

**Independent test**: `backlog.r8_452.ac03`

- [X] T012 [US3] Cases in tests/core_standalone/cancel_aftermath_check.cpp (`ac03`): a `SlowScriptedProvider` (tests/r6/provider_cancel/slow_provider.h) blocks a generation send on a worker; on the test thread `DocumentBridge::edit` (include/midigenesis/workspace/document_bridge.h) applies `exporter::setTrackMute` (include/midigenesis/export/mixer.h) and a steady clock measures each commit < 100 ms in 50 of 50 repetitions; after release the result is stored as a candidate on its base and main keeps the mute; provider send count 1, cancels 0; a locked track mute is refused at once; planted fault (a write transaction held across the send) fails
- [X] T013 [US3] Only if T012 finds a write held across a provider send: move that send outside the transaction in the file the failing case names (src/orchestration or src/workspace), keeping MG-339 intent/dispatch order

## Phase 6: Polish

- [X] T014 Add rows for the new tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv where the core filter drops them; honesty entry in tests/r6/end_user_paths/honesty-reasons.json if a new driver program is used
- [X] T015 Regenerate tests/resources/generated/reference/interfaces/interface-index.json for the `budget verify` row (MODE=write then MODE=check, "0 defects"); document the command in docs/cli/README.md
- [ ] T016 Build the needed targets, run the test regex above, fill plan Results in specs/2725-mg-2725-extends-mg-832-provider-cancel-and-timeouts-one-cancel-stops/plan.md, delete RESUME.md

## Dependencies

T001 → T002 → T003/T004 → (US1, US2, US3). US2's T010 needs T008; T013 only after T012 fails. T014..T016 after all stories.
Parallel: T003 and T004 touch different headers [can overlap]; T005-T006 (durable_critique.cpp) and T008 (provider_budget.cpp) can overlap; cases T007, T009, T012 share one file (sequential).

## Strategy

MVP is US1 (AC-1). US2 adds AC-2, US3 adds AC-3. Split: the on-screen mute acknowledgement and the studio display of the
round fields and verification verdicts (src/gui/track_mixer.cpp, src/gui/agent_findings_panel.cpp,
src/gui/provider_studio.cpp) need a new id in the studio window slot.

## Phase 7: Convergence

- [X] T017 In tests/core_standalone/cancel_aftermath_check.cpp (`ac01`) cancel a loop during its second round (the cancel flag set by the offline critique after round 1 is stored): round 1's stored record keeps its bytes and no record exists for the stopped round per FR-005 (partial)
- [X] T018 Exercise the rendering-failure branch of the round's rendered change (a version whose MIDI export fails) and check the record says so (`orch.critique.render`, no fingerprints, not "changed") per FR-003 (partial)

## Phase 8: Convergence

- [ ] T019 Make a cancel set while a critique round is being evaluated stop that round without writing its record (check the cancel flag after iterateCritique returns and before the round record is stored in src/orchestration/durable_critique.cpp), pass a cancel flag from the product loop caller (src/orchestration/full_song_workflow.cpp:956, reached by MCP song.compose_draft), and add the mid-round case to tests/core_standalone/cancel_aftermath_check.cpp (ac01) per FR-005 / US1 AC6 (partial)
- [ ] T020 Run verification in the studio window when the person opens a session's pending decisions (the GUI split of FR-011), with a registered tier_gate test of that window action, or bind the split id and record it in the ledger notes, per FR-011 (partial)
- [x] T021 (gate 38, run 20261231T112840Z at 61ca852466: backlog.r8_452.ac01 Passed; independent reader: yes, cancel_aftermath_check.cpp:160-197, read at 61ca852466, C:/GIT/MidiGenesis-tmp/closeout/reads-night-2-fixed-g38.md, sha256 79f3ca3148, section 34.2) Add an ac01 case whose round changes more than 64 notes: 64 changes listed in song order, cut flag set, counts equal to the record's added/removed/modified counts, per FR-002 / US1 AC4 (partial)
