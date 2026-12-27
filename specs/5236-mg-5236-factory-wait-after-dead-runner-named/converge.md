# Converge: MG-5236, a dead runner's empty lock file blocks no usage reading

**Reader**: outside reader, agent a8ad4ef11ed37e859 (wrote neither the code nor the spec)
**Date**: 2026-12-27
**Read at**: b53acb093ff449c3e71ce7506d8ecc5ae25ad17a. Product code and tests are the same as at 9127ac331d, the commit the logs belong to.
**How**: reading only. Nothing was built or run by the reader. Qt's source was read for 6.8.3 and 6.11.1.

## Verdict

**Converged.** Every requirement, success criterion and scenario is met. No unbuilt work is left in the code. FR-008 and story 2 scenario 3 (Linux and macOS) are met by reading only; their test part P has not run yet. One test point should be repaired and blocks nothing: part F checks too early (see "Open points").

## Sources

- **Red**: `C:/GIT/MidiGenesis-tmp/slot4-next/red5236-08c2f3d2c3-ctest.log`. Its product code is that of 219de4ee7d (compared).
- **Green**: `C:/GIT/MidiGenesis-tmp/slot4-next/green5236-9127ac331d-ctest.log`, 106 of 106 passed. The build log `green5236c-build.log` names 9127ac331d.
- **Repeats**: `C:/GIT/MidiGenesis-tmp/slot4-next/hang/repaired/summary.tsv`, 150 of 150 green, 14.71 to 52.08 seconds. The 150 run logs agree.
- **Parts A to F and P**: `cli.factory_usage_lock_leftover`.
- **Write lock test**: `anOwnerlessWriteLockIsTakenOnlyWhenNobodyHoldsIt` in `test_claude_cli_usage_reader`.

## Requirements

| Id | Result | Shown by |
|---|---|---|
| FR-001 | met | A and B; the write lock test. Red before, green after |
| FR-002 | met | B: the first reading comes 9.9 s or more after the file was made |
| FR-003 | met | C; the write lock test with the file held open. "Whatever its time" for a file held open with a time ahead: by reading, no test |
| FR-004 | met | D |
| FR-005 | met | E: a living owner is waited for, a dead one is not. An owner from before a restart of the computer: by reading |
| FR-006 | met | One class, eight places, `setStaleLockTime` only in `src/qt/usage_lock.h` (search). Tests reach the turn and one of the seven write places |
| FR-007 | met | E holds the lock as the older program does. Names and form are Qt's, unchanged (reading) |
| FR-008 | met by reading | The stale time stays 0 there. Part P is written but has not run on Linux or macOS |
| FR-009 | met | C and E: once, with the file. A: never. The line during an open start, and the line without a file: by reading, no test |
| FR-010 | met | Reading of the change; the 106 green tests |

## Success criteria

| Id | Result | Shown by |
|---|---|---|
| SC-001 | met | A, green while up to seven other tests ran beside it |
| SC-002 | met | C: no reading in 14 seconds |
| SC-003 | met | Repeats: 150 of 150, the longest 52.08 seconds |
| SC-004 | met for the area | Green: usage reader, factory and Stop tests. This feature changed no older expectation. The whole product suite is the gate's part |

## Acceptance scenarios

| Scenario | Result | Shown by |
|---|---|---|
| Story 1, 1 (old file) | met | A |
| Story 1, 2 (young file) | met | B |
| Story 1, 3 (file of the older program) | met | A; the recorded file of the real fault also had 0 bytes |
| Story 1, 4 (write lock) | met | The write lock test, through clearing a stop, not through a whole run |
| Story 2, 1 (slow living program) | met | C |
| Story 2, 2 (living owner) | met | E |
| Story 2, 3 (Linux, macOS) | met by reading | P has not run yet |
| Story 3, 1 (the line after 5 s) | met | C and E |
| Story 3, 2 (no line within 5 s) | met | A |
| Story 3, 3 (once per wait) | met | C and E count exactly one |

The edge case "a second waiting run takes the file first" is met by reading (Qt's helper lock and the open handle). Part F supports it only in part, see below.

## The last change, 9127ac331d

- The contract's words and the code comment about a dead reader are now right.
- Part F is better: both runs now usually wait at the same young file, and the run that reads is found by the owner's name.
- Part F still checks too early. See the first open point.

## Open points (none blocks)

1. **Part F, should be repaired.** `test_factory_usage_lock_leftover.cpp:243-253`. Both runs begin to wait about 2 s after the file is made, so the waiting line normally comes after about 7 s. The file is taken only after 10 s. The line is therefore already there when the first reading starts, and the count is checked at once. A second reading that starts a quarter of a second later would not be seen. Repair: after the line, hold the first reading for 3 more seconds, then count. Two programs at once are ruled out by C, E and Qt's source, so no requirement depends on F.
2. **Part P** must be green in the Linux and macOS CI.
3. **Wording.** The waiting line still waits for the owner.
4. **Not tested, only read**: the line during an open start, six of the seven write places, and Qt's own extra lines for a file time ahead.

## Boxes

- requirements.md, "Feature meets measurable outcomes": **met** with these logs.
- All other checklist boxes are carried by the reader's two reports.
- tasks.md: every ticked task is done. Two sources are named not quite rightly:
  - T002 names the reader for part F, but the second report said that F could pass for a wrong reason. The green log carries only that F passes.
  - T004 names the reader for the revision of the red log, but the first report said that the log names none. The reader has now confirmed it: `red5236-build.log` names 34854b8c96, and `src` and `include` are the same at 219de4ee7d and 08c2f3d2c3.

## Qt 6.11.1 (the PC) and 6.8.3 (CI)

The Windows part relies on nothing that differs.

- **The same in both**: the file is made and held open in one step, others may only read it, the age is compared without its sign, the helper lock, the second look, and the exit code 0xF291.
- **Different, without effect here**: 6.8.3 removes the file with `DeleteFile`, 6.11.1 opens it alone and deletes it on closing. Both fail while a holder has it open. If another program is just reading the file, the removal fails and is tried again shortly after.
- Not seen: a CI run with 6.8.3 for this commit.
