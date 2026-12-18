# Quickstart

After the final test run: `ctest --preset windows-msvc-release -R "backlog.mg_3525"`. On a Mac press Enter in the four lists once by hand.
Not run in this build round.

## Evidence (2026-12-18, Windows Release, slot-7 on origin/proto/1217 25c2cb062)

- `backlog.mg_3525.ac01_reader_refuses_each_limit`, `backlog.mg_3525.ac02_enter_in_lists` and `test_enter_key`: 3/3
  passed (the planted list that ignores Enter is part of test_enter_key and is refused there).
- The touched lists' own tests: test_instrument_browser, test_instrument_browser_panel, test_panels_tab,
  test_start_screen, test_settings_window, core.instrument_browser_standalone, core.shell_start_screen: 7/7 passed.
- Still open in T005: the macOS compile of the four `#ifdef Q_OS_MACOS` call sites (instrument_browser.cpp,
  panels_tab.cpp, start_screen.cpp, settings_window.cpp). It needs the Mac (macos-ci or the Mac session); this
  Windows host cannot build it.
