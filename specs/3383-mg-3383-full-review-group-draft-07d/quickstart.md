# Quickstart: check MG-3383

1. Build mg_core_tests and midigenesis_ws (or the studio target that runs `studio screen`).
2. `ctest -N -R "^(core\.screen_common_label|core\.screen_weighted|core\.screen_.*|core\.r6_screen|cli\.r6_studio_screen|backlog\.r8_360\..*)$"` (not empty), then the same regex.
3. Expected: `core.screen_common_label` prints its OK line and "planted fault (any common sequence): caught";
   `cli.r6_studio_screen` passes with golden_screen.json unchanged.
