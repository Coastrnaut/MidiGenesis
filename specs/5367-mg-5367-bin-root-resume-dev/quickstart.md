# Quickstart: MG-5367

1. Build `mg_core_tests`, `mg_evidence`, `mg_evidence_poll`, `mg_repo_check`, `midigenesis`, `midigenesis_studio_core`.
2. `ctest -R "^evidence\.run_all_resume"`: all three tests pass. Made-up folders only.
3. The resume tests that must not change:
   `ctest -R "^evidence\.(run_all_resume_rerun_all|run_all_resume_kind|r7_run_all|run_all_named_sealed_refused|run_all_left_out_recorded|run_preflight_selftest)$"`.
   CTest must report 6 tests; a name that isn't registered is skipped without a word.

`evidence.run_all_resume_registered` isn't in the gate, for the reason given in MG-5366's quickstart (it takes too long), so it
needs a named log of its own. Limit: no registered test stops a run at every point (MG-5368).

Expected on the commit before the code: `evidence.run_all_resume_registered` fails with RRR-001 and RRR-002 (the resume isn't
refused, files change), RRR-003 (`--bin-root` isn't refused; `--dev-bin` names one file only) and RRR-004 (`--bin-root`
changes files). RRR-020 to RRR-022 pass.
