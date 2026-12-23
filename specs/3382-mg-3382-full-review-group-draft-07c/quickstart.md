# Quickstart: check MG-3382

1. Build mg_core_tests.
2. `ctest -R "^(core\.screen_local_summary|core\.screen_.*|backlog\.r8_360\..*)$"`.
3. Expected: the local_summary case prints its OK line; existing screen cases unchanged.
