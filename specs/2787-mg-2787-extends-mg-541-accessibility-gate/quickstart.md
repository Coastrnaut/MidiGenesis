# Quickstart: MG-2787
Build mg_core_tests and mg_studio_tests through the token; run
`ctest --preset agent-ninja-release -R "^backlog\.r8_514\."` (QT_QPA_PLATFORM=offscreen is set by the test).
Expected: 8 tests pass; each scan prints its counts (texts measured, panels scanned, elements checked).
