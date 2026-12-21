# Run record

2026-12-21, Windows x64, Release (windows-msvc-ninja), branch feat/g-task-runs.

| Test | Result |
|------|--------|
| `backlog.mg_2975.ac01_proposal_windows` | passed, 6 planted faults rejected |
| `backlog.mg_2975.ac02_invalid_proposals` | passed, 3 planted faults rejected |
| `backlog.mg_2975.ac03_limits_and_stop` | passed, 8 planted faults rejected |
| existing coordinator, specialist, role tool and role fallback tests | passed |

## Gap found and mended

Before the change to src/orchestration/coordinator.cpp `ac03_limits_and_stop` failed: with 25 output tokens for the session and
2 calls per role the requests asked for 25, 25, 5 and 5 tokens, although 15 were left at the second. The second review of
a role now gets what the first one left, and the log names the end of the budget at once.

## Corrected in the test

- Calls are counted for the role that ran. A role may use the review of another role, whose name then stands in the outcomes.
- "No effect" is tried with a mute state that is already set. Naming the sound a track already has writes it into the plan,
  which is a change.
- A specialist may name another engine for its own track. The test checks that the bars outside keep their engine record; the
  clarification and FR-001 say so.
