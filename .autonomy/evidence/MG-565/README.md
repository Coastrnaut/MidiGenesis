# MG-565 Concurrent edit race: evidence

Source base: the MG-564 commit (the feature commit follows it). Host: owner's Windows 11 development machine, MSVC + Qt
6.11.1, other worktree builds running concurrently (host memory pressure reported by the lead; builds at -j 6).
Light-check policy: Release build + targeted ctest; the feature changes no product code (test only), so the core-only
build is unchanged from MG-564 (core ctest in core-ctest.log).

| Log | What |
|---|---|
| build-red.log, build-red2.log | First builds of the new test (compile errors fixed: ambiguous names between the workspace and orchestration namespaces) |
| red-phase.log | First run, before any oracle correction: the test crashed in its own oracle (it compared the empty first version of the fixture note by note) |
| test_fault_edit_race-output.txt | Final QtTest output (one MG-565 line per slot) |
| ctest-release.log | Targeted Release ctest (edit race, edit sync, conflict resolution, candidate store, writer queue, branch switch, governance, docs): 66/66 passed (before the convergence slot; the final test output includes it) |
| core-ctest.log | Qt-free core tests of the orchestration/workspace race paths: 9/9 passed |
| analyze.md | /speckit-analyze report |

Product outcome: no defect found. Every stale approval was refused and either re-validated and approved (no collision)
or staged as a conflict and never applied; every manual edit prepared on an older version was refused; every history
held the rules of contracts/history-oracle.md.

Oracle correction during implementation (test, not product): the first oracle treated an edit that was later undone as
a "later change" of the suggestion's note and flagged a correct approval (schedule observe, edit lead, observe, stage,
edit bass bar 4, undo, approve: the note was back at its base value and the re-validated approval was right). FR-003 is
checked as a net change: the approval's parent must still hold the note's value from the suggestion's original base.

Results:

| Slot | Runs | Outcome |
|---|---|---|
| everyInterleaving | 42 (21 orderings x bass edit on bar 7 / bar 4) | 34 stale refusals, 4 re-validated approvals, 22 conflicts staged (never applied), 20 approvals; 0 rule violations |
| randomizedThreads | 40 runs, seeds 565000..565039, two real threads, 0..3 ms seeded delays | 39 stale refusals, 0 re-validated approvals, 24 conflicts staged, 16 approvals in the recorded run; 0 rule violations (the counts vary between runs: the seeds fix the delays, the operating system still schedules the threads) |
| approveWithoutCandidate (convergence) | 1 | an approval before anything was staged stores nothing; the history rules hold |

Many conflicts arise from read dependencies, not only from writing the same note: the bass specialist's read set covers
the whole bass track, so any change to the bass line after the suggestion's base stages the suggestion for review
(MG-365 rule, conservative by design).

Limits: thread schedules in the randomized runs are not exhaustive; one writer per song file (multi-process writers are
refused by the project lock, MG-325, not exercised here). No network code involved.
