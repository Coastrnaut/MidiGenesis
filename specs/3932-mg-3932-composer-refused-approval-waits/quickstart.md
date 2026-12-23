# Quickstart: MG-3932

1. Build `mg_studio_tests` and the program of `test_orch_state`.
2. `ctest -R "test_composer_session|test_document_workspace|test_orch_state" --timeout 900`
   (offscreen). Expected: all pass; the new slots are `refusedChangeStaysWaiting`, `refusedPlanStaysWaiting` and
   `failedSaveCanBeTriedAgain`, each for a classic song or a song folder as the contract says.
3. Planted fault: let `approveRow` call `state_->approve` before `doc_->approve`. Expected: the three slots fail.

By hand: lock the Lead track of a song, run an offline composer session from the plan, approve a change of Lead. The text
names the lock and the row still says that it waits. Approve a change of another track: it is applied.
