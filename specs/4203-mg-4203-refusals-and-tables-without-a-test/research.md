# Research: refusals and tables without a test

Read in the code of 3e88893a22 on 2026-12-22.

## D1: Can a walk reach `ws.service.locked`?

- **Finding**: `src/orchestration/change_walk.cpp` hands a walk with every change accepted to `approveCandidate`, and one with some changes to
  `checkNotePatch` and then to `DocumentBridge::approve`. Both end in `src/workspace/service.cpp`, which compares the version first
  (`ws.service.stale`) and the locks after it.
- **Finding**: a lock is a new version. So a walk that was started before it is out of date, and a proposal that breaks a lock that was already there is
  refused when it is stored. In the normal course nobody gets `ws.service.locked` from a walk; it is the second barrier.
- **Decision**: the test sets the version of the walk's record by hand to the locked one, so that only the lock check is left.

## D2: Two lock checks with one code

- **Finding**: the service refuses with `ws.service.locked` when locked notes differ, and also when the set of locks differs and the change is not a lock
  change. A proposal without the lock is stopped by the second check already, so it says nothing about the first.
- **Decision**: one case with a stored version that has the lock and other notes in the locked track, one case with a version without the lock. The first
  is made as a person's draft: change the notes, then lock the track. The test looks at the message too, to tell them apart.

## D3: Some changes accepted

- **Finding**: `checkNotePatch` compares the locks itself (`ingest.lock`), so the answer is `review.walk.revalidate` and the message ends with that code.

## D4: Read-only

- **Finding**: `WorkspaceService::commit` asks the store, and the store refuses to write too; its refusal is given the same code. A fault in one of them
  alone changes nothing, so the planted fault leaves both out.

## D5: The retired check

- **Finding**: `governance.r8_dispositions` and its self-test were registered by MG-1004 and taken out by cf1b87619f (15 December 2026, "retire
  historical checks"), together with `governance.r8_run_honesty` and others. No later commit registers a check of this table.
- **Finding**: the programs that read the table are `tools/repo_check/checks/dispositions.cpp`, `retirement.cpp` and `test_audit.cpp`, and two CMake
  drivers. None of them is registered as a test. People still add rows by hand (last on 21 and 22 December 2026).
- **Decision**: correct what the table says of its own check; do not register it again (lead's ruling). Keep the allowed values of a row, so that the
  program still reads the table when somebody runs it by hand.
- **Not chosen**: removing the two rows. The ledger asks for rows to be corrected, not removed.
