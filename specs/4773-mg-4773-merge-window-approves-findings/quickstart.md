# Quickstart (MG-4773)

1. Build `mg_studio_tests`.
2. `ctest -R "mg4773"` with `QT_QPA_PLATFORM=offscreen`: approve, one open, another answer, prepared again, no finding.
3. Put today's call back (the patch outside the repository): the test fails.
4. `ctest -R "studio_merge|semantic_merge"`: as before.
