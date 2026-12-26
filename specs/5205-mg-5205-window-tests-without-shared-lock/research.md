# Research: MG-5205

## 1. Is the reason for the lock still true?

- **Decision**: no, for programs started through MG_QTEST_MAIN or MG_QTEST_GUILESS_MAIN.
- **Rationale**: tests/support/mg_test_main.h gives each such process its own settings file and its own data folders, and its
  comment names this lock as what that replaced. test_review_hub has run without the lock since 2026-12-20 (MG-1204 amendment 001).
- **Evidence**: of the 117 programs holding the lock in gate 7, 91 are also registered whole, without the lock and not set to
  run alone; 263 of the changed tests are single parts of them. The other 178 changed tests (804 s in gate 7) run without
  the lock for the first time, so the proof runs matter most for them (evidence/tests.tsv, column reason).

## 2. What do the programs still share?

- Read in tests/gui, tests/qt, tests/support and src: the clipboard is per process on the offscreen platform (not checked by a
  run); none of the 25 programs looked at one by one uses a fixed port. The Documents folder is a default in src/gui (studio_shell.cpp, quick_start_wizard.cpp,
  mainwindow.cpp, ai_answer_box.cpp); no test names it. The temporary folder is used through unique folders.
- **Decision**: no further change; the proof runs would show a collision that reading missed.

## 3. Which tests keep the lock?

- **Decision**: 18. Three start the real studio program, which reads the person's own settings store. Fifteen come from the two
  programs with a plain main(), which get no folders of their own (test_dpi_scaling_ext 13, ux_baseline 2).
- **Alternatives considered**: give those two programs the isolation. That changes test programs, so it is out of scope; the
  18 took 117 s together in gate 7.

## 4. Tests that judge a time

- MG-1197 saw test_responsive_layout and usability.task_success_smoke fail beside other tests. Both already run alone and stay so.
- **Decision**: no changed test is exempt from the five runs; one failure puts the lock back (FR-006).

## 5. How to keep the lock from coming back

- **Decision**: the guard reads the registration files and allows only the names of FR-003. It takes about 2 s.
- **Alternatives considered**: reading the listing of all tests; slower, and it can't name the file. A comment only; that is what the
  last clean-up had, and the lock was copied 130 times after it.
