# Quickstart: check MG-3382

1. Build mg_core_tests.
2. `ctest -R "^(core\.screen_.*|core\.r6_screen|cli\.r6_studio_screen|backlog\.r8_360\..*|cli\.screen_local_summary)$"`.
3. Expected: the local_summary case prints its OK line; existing screen cases unchanged.
