# Quickstart: MG-967

1. `git merge main`; build Release (build token).
2. Snapshot main's properties for the eight names (MG-966 guide step 1) into evidence/properties-main.txt.
3. For each file in the plan order: write the map, the new test, the mutation cases; run the driver while the .py
   exists; compare properties; commit new + evidence + deletion + pending-list line.
4. Run: `ctest --preset agent-ninja-release -R "^(governance\.workspace_schema_oracle|governance\.workspace_sqlite_oracle|governance\.workspace_fault_oracle|governance\.workspace_envelope_oracle|governance\.reconcile_no_side_effects|workspace\.ws_cli_process|core\.timeline_readonly|benchmark\.round1_tool_mutation|governance\.r7_test_oracle_allowlist|governance\.r7_tests_no_holdout_names|governance\.r6_no_python_tooling)$"`
   - expect all pass; the two D2 tests still run their Python harnesses unless D2 was accepted.
5. Write evidence/retained.md for the D2 files and send the D2 question to research with the merge request.

Implemented (T016, 2026-12-07): each new test was committed with its registration first and the old harness was
deleted in a later commit of its own, after its mutation run (evidence/<stem>.mutation-log.txt, `mutation run: OK`)
showed old == new with the .py still present, so the old file stayed the oracle until then. Research ruled on D2 before
the gate (accepted with conditions); both D2 oracles stay Python per evidence/retained.md, so step 5 sends no question.
The mutation runs use `cmake -DSTEM=<stem> -DROOT=<slot> -DBIN=<build>/Release -DPYTHON=<python> -DWORK=<scratch>
-DCORE_TESTS=... -DQT_TESTS=... -DQT_BIN=<Qt bin> -P evidence/mutation-run.cmake` through the build token.
