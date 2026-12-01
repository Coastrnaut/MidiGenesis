# Host-independent studio tests (follow-up to MG-535 and MG-536) - evidence

Worktree agent run, 2026-12-01, on main 7198360f plus this change. Release build only (lead rules).

Problem: since MG-535/MG-536 the studio follows the Windows text size (registry TextScaleFactor) and "Show animations
in Windows" (SPI_GETCLIENTAREAANIMATION) when no choice is stored. On a machine with animations off, tests such as
test_keyboard_action_map (expects View > Reduce motion to toggle on) fail, and on a non-100 % text size every studio
test runs with scaled fonts; CI can differ from a developer machine.

Change:
- `src/gui/system_prefs.h/.cpp`: mode `neutral` (text size 100 %, animations on) or `follow` (host); from a test
  override, else the environment variable MIDIGENESIS_TEST_SYSTEM_PREFS, else follow (the application is unchanged).
  Pure resolution functions take injected host values; raw host readings stay available.
- `systemTextScalePercent()` (text_scale.cpp) and `systemAnimationsEnabled()` (motion_prefs.cpp) resolve the host
  reading through the mode; explicit test injections (`setSystemPercentForTest`, `setSystemAnimationsForTest`) still win.
- `tests/CMakeLists.txt`: the last block appends MIDIGENESIS_TEST_SYSTEM_PREFS=neutral to every test of the directory
  (the shared GUI test registration), so no individual test has to remember it.
- `tests/gui/test_system_prefs.cpp` (RUN_SERIAL): suite runs pinned; environment parsing; pinned and follow modes with
  injected host values (100..225 %, animations on/off); live readings per mode; a studio window pinned ignores the
  host; a studio window in follow mode follows injected host values (animations off -> reduced motion on; 175 % ->
  font x1.75); injections win while pinned.

Host of this run: TextScaleFactor absent (100 %), animations on. The failure mode therefore could not be reproduced
from the host itself; it is reproduced by injection in `studioFollowsInjectedSystem` (follow mode, animations off ->
reduced motion on, which is exactly what made test_keyboard_action_map's toggle expectation fail on such machines).

Files: `ctest-release-full.log` (full Release suite), `test_system_prefs.txt`.
