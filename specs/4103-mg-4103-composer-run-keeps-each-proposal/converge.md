# Converge: MG-4103 (speckit-converge, 2026-12-23, slot 7, after the slot's targeted run)

Outcome: converged; tasks.md unchanged by converge (T014 and T020, the build and plant runs, are ticked with this evidence). Checked
8 FR, 4 SC, 4 acceptance scenarios (US1 AC1-2, US2 AC1, US3 AC1), 6 edge cases, the plan's touch-points, the Phase 7
convergence tasks T015-T019 and constitution I-VII. Judged by reading the code of combo/slot7-r2
(fix/mg-4103-composer-keeps-each for these files); no script. Evidence: the slot's run of 2026-12-23 after the probe fix
(d1bc994a16): backlog.mg4103.ac01..ac08, ac03_hook_core, test_composer_session and test_composer_session_ext, 11 of 11
pass; the coordinator role tests (core.role_*, backlog.mg_2975.*, backlog.cap_0214/0536.*) pass in the combined run;
the planted faults, plant builds of 2026-12-23 in slot 7 (patches C:/GIT/MidiGenesis-tmp/spec-handover/slot7-plants-r7-all.patch and slot7-plant-4103-t015-t018.patch; results and logs in C:/GIT/MidiGenesis-tmp/spec-handover/slot7-plants-r7-run/ and slot7-plants-4103-t015-t018-run/; the sources were restored and `git grep MG_PLANT_ -- src include` finds nothing): MG_PLANT_MG4103 (end-only storing, T013) fails 6 of 9 (ac01, ac02, ac03_storing_fails, ac05, ac06, ac07); MG_PLANT_MG4103_STATUS (T015) fails ac04; MG_PLANT_MG4103_KEPT (T016) fails ac03_storing_fails and ac05; MG_PLANT_MG4103_BASE (T017) fails ac07, and ac06 since 05794491ba checks the candidate's first parent; MG_PLANT_MG4103_ONCE (T018) fails ac01 and ac08. The clean run after the restore: 76 of 76 of the slot's targeted set (C:/GIT/MidiGenesis-tmp/slot7-t2-clean.log) and 39 of 39 orchestration, role and tool-loop neighbours.

| Item | Met by (code / test) | Evidence | Gap |
|------|----------------------|----------|-----|
| FR-001 | src/orchestration/coordinator.cpp:853-862 `keepAnswer` (each tools-off answer with proposals handed over before the next request), :988 (called after each role's answer); src/gui/composer_session.cpp:853-866 `keepAnswerFromRun` (waits until the window thread stored it), :868-930 `keepAnswerNow` (one candidate per proposal, then the session record) | ac03_hook_core: keeps before the failing request; `keptAsTheyArrive`: the record is "running" with the stored candidates while the failing request is in flight | none |
| FR-002 | composer_session.cpp:718-746 `proposalRows` (the run's rows while running, approvable only after it ended; stored-only rows from `keptOnly`, :934) | `keptAsTheyArrive`: after the run each stored proposal is listed once with the same candidate, approvable | none |
| FR-003 | the coordinator's log names each request's role and the failure (coordinator.cpp:857-858 for a keep refusal; the provider failure logged by the step); the session record lists every role with its state (composer_session.cpp:761-768) | `keptAsTheyArrive`: the log names `mock.overloaded`; `storingFails`, `branchChangeStops`: the error is named | none |
| FR-004 | composer_session.cpp:1008-1036 `restoreFromWorkspace` (read only; nothing is prepared or sent) | `reopenAfterCrash`: the provider supplier is asked 0 times on reopen, the stored answers are approvable | none |
| FR-005 | composer_session.cpp:1035-1036 (status: interrupted, the stored answers listed, nothing sent again) | `reopenAfterCrash`: status contains "interrupted" | none |
| FR-006 | keepAnswerNow returns a reason on a refused store (:905, :919), the coordinator ends the run failed `orch.coord.keep` and sends nothing more; a changed branch stops the run (:874-876) | `storingFails`: sent == the second answer's request, Failed, `orch.coord.keep`, the first answer's proposals approvable; `branchChangeStops`: sent == k[0], "branch changed" | none |
| FR-007 | the hook is set only for tools off with a provider (composer_session.cpp:418-421); approvals go through `acceptStoredCandidate` with its lock and stale checks (:971) | test_composer_session(_ext) pass; `editDuringRun`: approval refused `ws.service.stale`; `decisionsKeepTheirStatus` | none |
| FR-008 | tests/gui/test_mg4103_composer_keeps_each.cpp: the studio's composer session, offscreen, a scripted labelled stand-in | the eight slots | none |
| SC-001 | as FR-001/002 | `keptAsTheyArrive` | none |
| SC-002 | as FR-004/005 | `reopenAfterCrash` | none |
| SC-003 | as FR-006 | `storingFails` | none |
| SC-004 | MG_PLANT_MG4103: `keepAnswerNow` stores nothing (end-only storing) | MG_PLANT_MG4103 fails ac01, ac02, ac03_storing_fails, ac05, ac06 and ac07; the T015-T018 plants each fail their test (see the evidence line) | none |
| Edge: an answer with no proposal | `keepAnswer` returns at once (coordinator.cpp:854) | ac03_hook_core probe (sends without keeps) | none |
| Edge: cancel during the run | stored answers kept, nothing more sent (`closing_`, :861) | `cancelKeepsStored` | none |
| Edge: stale or changed song at approval | as FR-007 | `editDuringRun` | none |
| Edge: locks | the candidate is staged by the session's state as the review would (:885-889) | by reading; approvals' lock checks unchanged | none |
| Edge: offline runs, tools on | no hook (:418-421) | test_composer_session(_ext) | none |
| Edge: never stored twice | `buildRecord` reuses the stored candidate for a listed id and appends only kept entries not yet listed | `keptAsTheyArrive`: one candidate branch per proposal; `briefPlanOnce`: the plan listed once | none |
| Constitution II (no automatic resend, nothing sent on reopen) | FR-004, FR-006 | ac02, ac03 | none |


## Round 3 (reader K, C:/GIT/MidiGenesis-tmp/rechecks/round3-read-k.md), at combo/slot7-r2

Results are filled in from the round-3 run (logs in C:/GIT/MidiGenesis-tmp/spec6-logs/slot7/round3/: targeted-clean.log, neighbours-clean.log, plant-<switch>.log, plants.txt). Run 2026-12-23 on combo/slot7-r2 b96424f2be: clean build rc=0, targeted 79 of 79, neighbours 66 of 66, five plants each red only where expected, restored build rc=0, `git grep MG_PLANT_` rc=1.

| Point | Met by (code / test) | Evidence | Result |
|---|---|---|---|
| FR-006/SC-003: the unstored answer is not lost | src/orchestration/coordinator.cpp:992 (review(snap) before the failed end: listed for approval); src/gui/composer_session.cpp:992 noteUnsavedAnswer, called at :159 after persist | storingFails: the second answer is listed, the status says "not saved yet", after the next save it is stored (tests/gui/test_mg4103_composer_keeps_each.cpp:323) | pass: ac03_storing_fails passed (targeted-clean.log) |
| Edge: branch change during the run | the same path (keep refused, review, failed end) | branchChangeStops: the rows include the last role's (:378-383) | pass: ac07_branch_change_stops passed |
| Core check: the refused answer is handed over, waiting >= 1 | tests/core_standalone/mg4103_answer_hook_check.cpp:188-190 | backlog.mg4103.ac03_hook_core | pass: ac03_hook_core passed |
| FR-003 calls counted | usage().providerCalls equals the stand-in's requests | keptAsTheyArrive (:277) | pass: ac01_kept_as_they_arrive passed |
| FR-004 nothing sent on reopen | reopenAfterCrash asserts "nothing was sent again" | ac02 | pass: ac02_reopen_after_crash passed |
| Clarification 1, FR-008, plan, docs/guides/ai-composer.md:60 | corrected text (a new run lists only its own answers; earlier ones stay as draft versions) | text | done (T021-T027) |
| SC-004 plant | MG_PLANT_MG4103_REVIEW: no review before the failed end | storingFails and ac03_hook_core red expected | pass: MG_PLANT_MG4103_REVIEW fails ac03_storing_fails ('!second.empty()'), ac03_hook_core and ac07_branch_change_stops (the same path, row 2), 6 of 9 others pass (plants.txt) |
