# Contract: history integration gate (MG-391)

`core.workspace_history_integration_standalone` prints `workspace_history_integration_check: OK` only when, for 200 seeds
x 30 steps: 0 lost versions, 0 graph findings, 0 locked-note changes, every stale attempt refused with the store
unchanged, every lock-bypass attempt refused or reported as a conflict, and every restart reproduced heads, undo states,
names and history. It prints the per-operation counts and refusal counts.

`test_history_integration` passes only when the SQLite scenario reproduces the history after every reopen, refuses the
stale approval prepared before a restart, and the archive roundtrip yields an equal history description with every
version decoding.
