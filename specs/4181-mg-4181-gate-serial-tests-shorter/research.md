# Research: why each serial test runs alone

Read on 2026-12-22 at 1ef709cde5. Times: gate of fb5dd0b012, 2026-12-22 18:10 EST (937 s serial), and the quiet night gate
(468 s). Full table: [evidence/serial-tests.tsv](evidence/serial-tests.tsv).

## R1 core.experiment_receipts: the cause is named (AC-4)

- **Decision**: parallel, with its lock on `experiment_review_scratch`.
- **Rationale**: the test compares the MIDI hashes of a first and a second search. The first had a 60 s search budget; on a busy
  machine the budget cut it short, so the second found something else. 72a288fd49 (2026-12-21 03:17) gives 400 s and asserts
  that no search was cut. The serial setting came earlier (3a2356e849, 2026-12-20 19:31).
- **Rest risk**: its experiment part scores one choice under the product's 90 s limit. The proof runs decide.
- **Alternatives**: keep it serial (93 s in this gate, 46 s at night) with a reason that no longer holds.

## R2 evidence.r7_run_entry

- **Decision**: parallel.
- **Rationale**: the failure of 2026-12-08 (1b7dc3fdc1) came from a git status call that reached the source tree from a planted
  folder without its own repository. 3d549f6a99 (2026-12-09) reads status only when the planted folder is its own repository.
  The test's planted folders are in the temp folder, and it only reads the source tree's files.
- **Alternatives**: a lock with every writer into the source tree; MG-1198 found they cannot be named.

## R3 evidence.r6_fz01_freeze_tools

- **Decision**: parallel.
- **Rationale**: one step asks for the freeze verdict of the source tree and asserts that a verdict with an outcome is printed.
  It accepts either outcome, so a file another test leaves there changes nothing. All other steps use the test's own work folder.
- **Alternatives**: split off that step; not needed.

## R4 crash, storage and import tests

- **Decision**: twelve tests parallel (Story 2 of the spec).
- **Rationale**: each uses its own temporary folder. Helper processes are started and killed through their own handle, never by
  name. No machine-wide name, registry key, port or fixed path was found. Their waits are 10 to 120 s and only guard against a hang.
  The crash tests write one record each, under their own name, for the fault tally, which runs after all of them.
- **Checked closely**: the "debounce-elapsed" step waits 2.6 s for a save due after 2 s. Under load the save can only come
  within the same event loop before or together with the end of the wait; the proof runs decide.
- **Alternatives**: one lock for the family; not needed, and it would make a chain of 100 s.

## R5 tests that stay serial

- cli.experiment_atomic_bundles (166 s): the product's 90 s limit for each choice left a choice unscored on 2026-12-17.
  Splitting off its other parts is possible, but the time of each choice under load must be measured first.
- cli.morph_score_deep (138 s): asserts up to 200 settings within the default 300 s; nearly all of its time is that check.
- usability.task_success_smoke (31 s): waits of 2 to 15 s in most journeys; one failed beside others on 2026-12-10.
- Benchmarks, frame and memory budgets, wall limits, the 5 ms and 50 ms checks: they measure or judge time.
- test_responsive_layout (three sizes, 29 s): one hung for 300 s beside others on 2026-12-10, cause not known.
- Small tests (under 1 s) without a written reason: about 9 s together, left as they are.
