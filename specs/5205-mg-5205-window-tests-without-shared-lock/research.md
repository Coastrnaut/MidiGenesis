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
  mainwindow.cpp, ai_answer_box.cpp); no test names it. Each run has a temporary folder of its own (MG-4426). The key store has one lock name for the
  whole computer (`mgkeyring-store`); it is held for moments, and tests without the window lock share it already.
- **Decision**: no further change; the proof runs would show a collision that reading missed.

## 3. Which tests keep the lock?

- **Decision**: 20. Five start the real studio program; each has a profile of its own since MG-5234, so keeping them apart is the
  careful choice and no longer a need. Fifteen come from the two
  programs with a plain main(), which get no folders of their own (test_dpi_scaling_ext 13, ux_baseline 2).
- **Alternatives considered**: give those two programs the isolation. That changes test programs, so it is out of scope; the
  18 of gate 7 took 117 s together there.

## 3a. Tests written since gate 7

- **Decision**: 625 more lose the lock, two keep it (section 3). Their names come from the generated test files of the tree of candidate g35
  (ede17c2281, which contains cbf88a195b), read by a script; each program's source has the QtTest entry with QtTestIsolation.
- **Main at d42fac0dee (2026-12-31)**: one more test held the lock, backlog.rr05_0014.ac01_view_back_bar12 (test_view_history, QtTest entry); it loses it, so 1066 in all.
- **Evidence**: evidence/tests.tsv, the rows without a gate 7 time. 264 of them run without the lock for the first time.

## 4. Tests that judge a time

- MG-1197 saw test_responsive_layout and usability.task_success_smoke fail beside other tests. Both already run alone and stay so.
- **Decision**: no changed test is exempt from the five runs; one failure puts the lock back (FR-006).

## 5. How to keep the lock from coming back

- **Decision**: the guard reads the registration files and allows only the names of FR-003. It takes about 2 s.
- **Alternatives considered**: reading the listing of all tests; slower, and it can't name the file. A comment only; that is what the
  last clean-up had, and the lock was copied 130 times after it.
