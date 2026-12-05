# Chore: test_studio_pages intermittent failure (throughput rule 3 follow-up)

Trigger: gate T (b3e423e8) listed `test_studio_pages` in known-flaky.txt (failed in 6.10 s, passed on the rerun in
14.26 s). Repeating it in slot-1 failed about 1 run in 5 to 7, always with no output and no exit code shown.

## Why there was no output

None of the Qt test programs printed anything under CTest here, not even when they passed. On Windows, Qt sends
QtTest's plain-text log (and qDebug/qWarning) to `OutputDebugString` rather than stdout/stderr when the process has no
console window. CTest started by an agent or a gate worktree has no console, so the log never reached CTest. CI does
have a console, which is why CI logs show QtTest output.

Fix: the Qt test runners (`mg_qt_tests`, `mg_studio_tests`) set `QT_FORCE_STDERR_LOGGING=1` unless it is already set
(`tests/support/mg_headless.h`, `prepareHeadlessStart`). After that, QtTest writes to stdout whether or not a console
exists, and `ctest --output-on-failure` or `-V` shows the PASS/FAIL lines.

## Root cause of the failure

With output visible, the failing slot was `TestStudioPages::noStaleDockTabStrips`:

    FAIL!  : TestStudioPages::noStaleDockTabStrips() 'anyOpen' returned FALSE. (round 0 arrange/professional:
    tab strip [Section inspector | Arrangement templates] at 1095,518 305x24 names no open dock)

The test fails early and returns, which is why failing runs took about 6 s against 14-17 s for passing runs. The
diagnostic added to the test (see `natural_failure_diagnostic.log`) showed the following at the moment of failure:

- both docks were hidden;
- the right panel area had just been folded automatically (status bar: "Panels folded to keep the editor usable in
  this window size: right");
- the strip was gone after 1 s more of event processing, with no deferred delete involved.

So this is a timing race in the test, not a product defect. The `StudioShell` automatic fit is a 60 ms single-shot
timer started by every layout, level, page or size change. On a loaded machine it ran as late as 238 ms (measured), and
one event pass can outlast the window. The test pumped events for a fixed 250 ms and then read the tab strips. When the
fit folded the right area in the last pass, the posted QMainWindow layout pass that hides the folded group's strip had
not run yet.

The retired-strip bug this test guards (strips that never go without a running event loop) is unaffected. Those strips
are still caught because they never clear.

## Fix

- `StudioShell::fitPending()` (`src/gui/studio_shell.h/.cpp`) says whether the automatic fit has yet to run. Callers
  that drive the window with events only (tests, the screenshot tool) can wait for it.
- `noStaleDockTabStrips` (`tests/gui/test_studio_pages.cpp`) settles the window before each check:
  1. the 250 ms event pump as before;
  2. events until `fitPending()` is false, failing with a message if that takes more than 10 s;
  3. at least one more event pass for the fit's posted layout pass.
  It still never runs deferred deletes. No retry loop and no timeout change.
- Diagnostic: a failing strip check now prints each named dock's hidden/visible/floating state, the fold flags, the
  status bar message, and whether the strip was still shown after 1 s more of event processing (transient or stuck).
- Fault injection: `MG_TEST_STUDIO_PAGES_LATE_FIT=1` holds the fit timer during the pump and runs the fit right after
  it, which forces the losing order deterministically.

## Commands and results

Release build only (B6: no core presets). `QT_FORCE_STDERR_LOGGING=1` was set by hand for the runs before the runner
change.

| Run | Result | Log |
|---|---|---|
| `ctest -R "^test_studio_pages$" --repeat until-fail:40 --output-on-failure` (pre-fix, diagnostics on) | failed on run 21 | `natural_failure_diagnostic.log` |
| `MG_TEST_STUDIO_PAGES_LATE_FIT=1 ctest -R "^test_studio_pages$" --output-on-failure` (pre-fix wait, injection on) | failed, same signature (edit/professional, right fold, strip transient) | `forced_late_fit_prefix.log` |
| `MG_TEST_STUDIO_PAGES_LATE_FIT=1 ctest -R "^test_studio_pages$" --repeat until-fail:10` (fixed) | 10 of 10 passed | `forced_late_fit_fixed.log` |
| `ctest --preset windows-msvc-release -R "^test_studio_pages$" --repeat until-fail:50 -j 1` (fixed) | 50 of 50 passed | `repeat50_fixed.log` |
| `ctest --preset windows-msvc-release -R "^(test_studio_.*|test_panels_tab|test_shell_.*|r6_connect_flow.*)$" -j 8` | 17 of 17 passed | `studio_suites.log` |
| `ctest --preset windows-msvc-release -j 8` after merging main | 1329 of 1329 passed (815 s) | `full_release_ctest.log` |

Paths in the logs are redacted to `%USERPROFILE%`.
