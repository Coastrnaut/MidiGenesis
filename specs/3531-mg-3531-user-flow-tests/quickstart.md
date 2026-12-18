# Quickstart: MG-3531 first slice

From the slot root, after a Release build (agent-ninja-release):

```text
ctest -C Release -R "^(docs\.user_flows|docs\.failure_paths|core\.propose_change_fuzz|core\.propose_change_fuzz_planted|test_layered_roll_move|studio\.startup_workspace)$" --output-on-failure
```

Expected: all pass. `docs.user_flows` prints 8 covered, 11 open. `docs.failure_paths` reports 32 of 33 paths covered.

Planted run of the piano-roll test (must fail):

```text
set MG_3531_PLANT=phantom
mg_studio_tests test_layered_roll_move lockedRefusalAddsNoUndoStep
```

## Evidence

Build 2026-12-18 (agent-ninja-release on feat/mg-3531-flow-tests, 0 errors).

- Targeted run (7 tests: docs.user_flows, docs.failure_paths, core.propose_change_fuzz, core.propose_change_fuzz_planted,
  test_layered_roll_move, studio.startup_workspace, core.role_tool_use): 7/7 passed.
  - `user_flows: OK 19 rows (covered 8, open 11), 6 planted copies refused`
  - `failure_paths: OK 33 paths (32 covered, 1 open); 6 planted cases rejected` (S-19 stays open)
  - `propose_change_fuzz_check: OK (512 cases, seed 3531; refused 377, accepted 135, staged 134, stage refused 1;
    accepted by class 0/0/0/37/13/85)`: no case changed the song, no refused case staged anything, no staged result
    broke the locked track, no locked-track change was accepted.
  - planted: `propose_change_fuzz_check: planted fault caught at case 47 (the song changed without the person)`
  - `studio_startup_workspace: OK (window shown on 'Flow W7-60', lock released by the studio, workspace written after
    exit; planted held refused)`
- Piano-roll planted run: `MG_3531_PLANT=phantom mg_studio_tests test_layered_roll_move lockedRefusalAddsNoUndoStep`
  fails at the comparison after the refusal (exit 1, 1 failed); without the variable the slot passes.
- Product guards (`ctest --preset agent-ninja-product`): 2398 tests, 2397 passed or skipped on this host (7 host
  skips), 1 failed: core.unspecified_order on src/analysis/profile_calibration.cpp:226, a file this feature does not
  touch (it came with the proto/1217 merge and is fixed on origin/proto/1217 0370082c3).
- No product change: `git diff b4ab22b99 HEAD -- src include` is empty.

## Found while testing (reported, not fixed)

- W7-57: File > New on a classic file song with unsaved changes replaces it without asking (Undo brings it back);
  `MainWindow::newSongCommand` asks only when a song workspace is attached. Backlog MG-1672 AC-1. Left open in the table.
- `midigenesis_ws compose` on a song whose harmony has a locked bar (tests/fixtures/mgl/workbench/plan.mgl imported)
  stops with exit 7 `ws.service.not_permitted: only the person can lock or unlock material`. Compose writes draft
  branches only, so the refusal protects the lock, but the message does not say that the composed song would drop it.
  studio.startup_workspace therefore uses its own song without locks.
