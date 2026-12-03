# MG-565 Concurrent edit race: research notes

Round 3 research note. Two new sources (S922, S923) inform MG-565; both are recorded in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S922 | Musuvathi et al., Finding and Reproducing Heisenbugs in Concurrent Programs (OSDI 2008) | Abstract; 1 Introduction | Controlling the schedule and enumerating interleavings finds ordering bugs stress testing misses and reproduces each one exactly. | With one writer per song, enumerating every ordering of the musician's and the assistant's steps is exhaustive for those steps and reproducible. | Random stress only (kept as a complement). | `test_fault_edit_race` everyInterleaving |
| S923 | Burckhardt et al., A Randomized Scheduler with Probabilistic Guarantees of Finding Bugs (MSR-TR-2010-3) | Abstract | A randomized scheduler finds bugs of small depth with a probability that can be bounded; many real bugs have small depth. | Seeded random delays on real threads add coverage of real timing; recorded seeds make a failure reproducible. | Unseeded stress (rejected). | `test_fault_edit_race` randomizedThreads |

Decisions without an external source:

- The oracle reads the stored history with its own read-only connection and compares every version with its parent by
  note: approvals equal parent plus exactly the suggestion's change, manual edits change exactly one note, undo equals its
  target, every version was committed on its parent, and no approval applies a note the musician changed after the
  suggestion's base.
- The musician's edits are prepared on the version last observed and committed against its token, so a moved head
  refuses them as the studio autosave does.

Limitations:

- Thread interleavings in the randomized runs are not exhaustive and the probability bound of S923 does not transfer
  exactly (delays rather than priorities).
- One writer per song file; multi-process writers are refused by the project lock (MG-325) and are not exercised here.
