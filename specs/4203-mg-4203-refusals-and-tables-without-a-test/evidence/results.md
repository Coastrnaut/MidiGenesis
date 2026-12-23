# MG-4203: test run and planted faults

22 December 2026, Windows, Release. The program was built from a local test branch: main, this branch, the other lock features of the same day and
switches for the planted faults (`MG_PLANT`), which are not on this branch. Without a switch the program runs as built from the branches.

## Test

`ctest --preset agent-ninja-release -R "^backlog\.r8_225\.ac01$"`: 1 of 1 passed.

## Planted faults

Each fault was switched on for one run of the same test and was off again afterwards. `change_walk_check.cpp` is `tests/core_standalone/change_walk_check.cpp`.

| Fault | What is left out | The test failed at | Message |
|---|---|---|---|
| 4203a | the song service does not compare locked notes | line 145, scenario 1, the proposal has the lock and changes the locked notes | the walk was applied: `CHECK failed: !r.ok()` |
| 4203b | the check of the accepted part does not compare locks | line 141, scenario 2 | expected `review.walk.revalidate` (`ingest.lock`), got `ws.service.locked` |
| 4203c | the service does not ask whether the song is read-only and does not translate the store's refusal | line 177, scenario 4 | expected `ws.service.read_only`, got `ws.store.read_only` |

With 4203b and 4203c something behind the left-out check still refused the walk, so nothing was written; the test failed because the person would get
another code.
