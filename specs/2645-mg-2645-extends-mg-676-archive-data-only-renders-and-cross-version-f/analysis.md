# Analysis (speckit-analyze, 2026-12-21)

| ID | Category | Severity | Location | Summary | Result |
|----|----------|----------|----------|---------|--------|
| I1 | Inconsistency | MEDIUM | contracts/check-archive.md | a take file of a later version was both a refusal (`ws.archive.version`) and a problem (`take.version`) | only the refusal is kept |
| O1 | Order | LOW | tasks.md | story 1 is built last although it is P1 | kept: its command prints what the others find |

FR-001 to FR-010 and SC-001 to SC-005 each have a task (10 of 10, 5 of 5). No constitution conflict, no unmapped task, no
open question.

## Results (Windows x64, Release, 2026-12-21)

- `backlog.r8_372.ac01` to `ac05`: 5 of 5 pass. `core.r6_archive_data_only`, `core.r6_archive_cross_version` and the archive, restore
  and backup tests pass. `core.workspace_archive_standalone` expected `ws.archive.manifest` for a later format; it now expects
  `ws.archive.version`, as FR-004 asks.
- `takes-01.mgarchive` (three takes, five versions) was written by the build of commit 20379e6048 on Windows x64.
- Not shown here: a pass on Linux or macOS. `ac01` checks both kept archives there in CI. A run on one computer does not replace that.
- SQLite refuses paths over 260 characters on Windows, so the test of the command works in a short folder.

## Planted faults

| Story | Fault | Caught by |
| --- | --- | --- |
| US2 | a take file of a later format is read as if it were known | `ac05` |
| US3 | the loss list counts no chords | `ac04` |
| US1, US4 | an archive written with the first two faults | `ac01`: the kept archive of an earlier build does not pass |

`ac03` changes every listed file in turn on each run, and `ac02` a note in each kind of take file.

Convergence (speckit-converge): 10 requirements, 5 success criteria and 4 stories checked against the code and tests; no open work.
