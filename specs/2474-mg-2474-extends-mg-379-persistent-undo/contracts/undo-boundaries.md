# Contract: undo boundaries and playable identity checks (MG-2474)

| Test | Mode | Asserts | Planted case |
|------|------|---------|--------------|
| backlog.r8_201.ac01 | `ac01` | flushes of 1, 3, 10 gestures (sync and async) give that many undo and redo steps after restart; each undo equals the state before its gesture; a lock gesture keeps kind lock_change | merged-boundaries |
| backlog.r8_201.ac02 | `ac02` | across person, assistant draft + approval and a second window, undo to each target gives equal Playable (bytes and fields) | tempo-kept |

Program: `mg_core_tests undo_boundaries_check <mode>`; prints `undo_boundaries_check: OK` only when the mode passes and
its planted case is rejected.
