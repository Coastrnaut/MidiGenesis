# Quickstart: MG-967

1. `git merge main`; build Release (build token).
2. Snapshot main's properties for the eight names (MG-966 guide step 1) into evidence/properties-main.txt.
3. For each file in the plan order: write the map, the new test, the mutation cases; run the driver while the .py
   exists; compare properties; commit new + evidence + deletion + pending-list line.
4. Run: `ctest --preset agent-ninja-release -R "^(governance\.workspace_schema_oracle|governance\.workspace_sqlite_oracle|governance\.workspace_fault_oracle|governance\.workspace_envelope_oracle|governance\.reconcile_no_side_effects|workspace\.ws_cli_process|core\.timeline_readonly|benchmark\.round1_tool_mutation|governance\.r7_test_oracle_allowlist|governance\.r7_tests_no_holdout_names|governance\.r6_no_python_tooling)$"`
   - expect all pass; the two D2 tests still run their Python harnesses unless D2 was accepted.
5. Write evidence/retained.md for the D2 files and send the D2 question to research with the merge request.
