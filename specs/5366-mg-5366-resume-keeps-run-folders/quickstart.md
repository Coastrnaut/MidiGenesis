# Quickstart: MG-5366

1. Build `mg_core_tests`, `mg_evidence`, `mg_evidence_poll`, `mg_repo_check`, `midigenesis`, `midigenesis_studio_core`.
2. `ctest -R "^evidence\.run_all_resume"`: both tests pass. Made-up folders only.
3. The resume tests that must not change:
   `ctest -R "^evidence\.(run_all_resume_rerun_all|r7_run_all|run_all_named_sealed_refused|run_all_left_out_recorded|run_preflight_selftest)$"`.
   CTest must report 5 tests; a name that isn't registered is skipped without a word.

Steps 2 and 3 aren't in the gate as a whole: `evidence.run_all_resume_kind` starts about as many run-alls as
`evidence.run_all_resume_rerun_all`, which took 37 to 60 s in earlier builds. So they need a named log of their own.
Limit: no registered test stops a run at every point (MG-5368).

Expected on the commit before the code: `evidence.run_all_resume_kind` fails with RRK-001..RRK-004 (the resume isn't
refused, files are gone or replaced) and RRK-010 (no kind in the journal). RRK-020..RRK-024 (own kind) pass.
