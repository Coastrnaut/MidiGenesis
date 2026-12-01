# Research: MG-339 Durable proposal receipt

New sources: S554 (Microsoft Learn, TerminateProcess), S555 (Qt 6 QProcess). Reused: S459, S553 (crash testing uses a
child process), S551/S552 (limits). Notes: docs/round3/research/mg-339-durable-proposal-receipt.md.

## Decision 1: Receipt = one transaction; available only after commit

- Rationale: section 5 item 2; SQLite atomic commit (S459). Returning the receipt after commit makes "available"
  imply durable at process level.
- Alternatives: show first, save on a timer (rejected by section 5: no timer-only persistence for costly AI outcomes).

## Decision 2: Crash by external TerminateProcess at a printed marker

- Rationale: TerminateProcess stops all threads unconditionally and the process cannot prevent it (S554); QProcess::kill
  uses it on Windows (S555). Printing a marker and blocking makes the point exact; SQLite's own crash tests also run the
  operation in a child process that the parent then inspects (S553 section 3.3).
- Alternatives: abort() in-process (rejected: runs CRT handlers); random-time kill (rejected: not precise).

## Decision 3: Recovery marks dispatched-without-candidate as uncertain; never resends

- Rationale: section 5 item 1 ("a crash around dispatch is conservatively uncertain") and item 4 (no automatic network
  on reopen).
- Alternatives: mark failed (rejected: claims knowledge the app does not have); auto-retry (rejected: duplicate charges).

## Limits

Process kill only; drive caches and power loss are not exercised (S551, S552).
