# MG-4181 proof

## Settings and test sources, before (1ef709cde5) and after

Compared from the registration files on 2026-12-22 (a script outside the repository; no configure and no build).

- Files changed outside this folder: six registration files under tests/. No test source, no file in cmake/ or tools/.
- In those six files everything apart from test properties is identical once comments are removed.
- Test properties differ for exactly 15 tests, and only by the missing RUN_SERIAL. Time limits, locks, labels, pass texts and
  environment are the same. The 15 are the rows marked `parallel` in [serial-tests.tsv](serial-tests.tsv).
- All six files parse.

So every test and every check in it is still there. How often a test is started per gate is unchanged too.

The same comparison on CTest's own listing (quickstart step 1) follows with the proof runs, because it needs a configure.

## Serial part before the change

| Gate (2026-12-22 EST) | Serial part | The 15 tests | Share |
|---|---|---|---|
| 18:10, fb5dd0b012 | 937 s | 329 s | 35% |
| 06:22 (run 20261222T112233Z) | 468 s | 143 s, without the two import tests, which did not exist yet | 31% |

## Proof runs

Not run yet: waiting for a slot (T010).
