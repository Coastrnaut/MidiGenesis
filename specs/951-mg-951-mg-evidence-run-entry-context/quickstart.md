# Quickstart: MG-951 validation

Prerequisites: a Release build (mg_evidence, mg_evidence_poll, midigenesis_ws, midigenesis_studio_core); MG-915, MG-909
and MG-930..934 on main. Dry runs on the planted root only (synthetic songs); never `--bin-root` on registered inputs,
never out/r6-holdout.

1. `ctest --preset windows-msvc-release -R "^evidence\.r7_run_entry$"`. Expected:
   - the wave 1 run folders are identical old vs new;
   - 7 preflight and 3 result planted faults stop alike;
   - 5 recorded-input faults and the call-log case give the same records;
   - the prereg form passes its 3 cases;
   - the test prints `r7_run_entry: OK`.
2. `ctest --preset windows-msvc-release -R "^research\.r7_runner_context$"`. Expected: the forwarding context matches
   the Context and the exception mapping holds; the test prints `r7_runner_context: OK`.
3. Read specs/951-mg-951-mg-evidence-run-entry-context/equivalence.md (inputs, classes, per-field verdicts, condition
   10 list) and the path-map rows.
