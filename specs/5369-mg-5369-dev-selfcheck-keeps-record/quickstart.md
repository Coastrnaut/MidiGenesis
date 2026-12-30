# Quickstart: MG-5369

1. On the tests' commit: `ctest -R "^evidence\.selfcheck_keeps_record$"` fails with SKR-002, SKR-003 and SKR-004 only.
2. On the tip it passes. Look at its time: over 10 s it leaves `MG_GATE_JOINED_TESTS` in tests/gate_scope.cmake.
3. Unchanged tests still pass: `ctest -R "^(governance\.r6_selfcheck_(preflight|postflight|planted)|evidence\.(r7_selfcheck|r7_run_all|run_all_resume_registered))$"`.
   Name the count that CTest reports; tests that aren't registered any more are said so.
