# Research: Tests and the gate clean up their temporary folders

## R1 One folder per run instead of a sweep by name

- **Decision**: redirect the temporary folder of each run.
- **Rationale**: the folders found on 2026-12-23 are named after the runner (`mg_qt_tests-XXXXXX`,
  `mg_studio_tests-XXXXXX`: default names of a Qt class) or a feature (`mg-archive-large-XXXXXX`). Nothing tells which
  test made them or whether it still runs, so a sweep by name would be a guess. In a run folder the owner is known, and no test has to change.
- **Alternatives**: a sweep in each test (78 files use the present helper); age limit only (a day of full disks, and it
  removes folders of long runs).

## R2 How to know that a run is still going on

- **Decision**: a held file.
- **Rationale**: the operating system lets go of it at every kind of end, also a kill or power cut. Process numbers are
  used again. Tried on 2026-12-23: renaming a folder succeeds on Windows while a program from it runs, so a rename is no
  proof either.

## R3 Child programs

- **Decision**: a test program started by another one holds the same note.
- **Rationale**: a killed test may leave its helper program running in the folder. On Windows the runner's job ends such
  helpers; elsewhere they can go on. Other programs (git, the command line program) can't hold the note; passing them the
  open file would keep folders for good when they start a background service.

## R4 Path length

- **Decision**: `mgt-` + 6 characters + `-` + process number in base 36; the program's name is in the note.
- **Rationale**: some tests build deep folders; Windows refuses paths over 260 characters. With the gate's folder the
  start is about 53 characters, as long as the temporary folder of the hosted Windows runners (52), where the suite passes.

## R5 Where the `r7_e..._old_` folders come from

- **Finding**: `pair_run(..., keep=True)` in the entry tests of E04, E50, E56 and E58 keeps both sides, and its only caller
  takes just the new side. One folder stays at every run.
- **Decision**: with `keep`, only the new side is kept.

## R6 governance.temp_leak

- **Finding**: it counts what subjects leave in their own temporary folder. For programs of the runners the run folder
  takes every file, so the count now checks the shared removal. The check keeps its worth for the other subjects and as
  a guard on the shared code.
