# Quickstart: MG-5367

1. Build `mg_core_tests`, `mg_evidence`, `mg_evidence_poll`, `mg_repo_check`, `midigenesis`, `midigenesis_studio_core`.
2. `ctest -R "^evidence\.run_all_resume"`: all three tests pass. Made-up folders only.
3. The contracts that must not change: `ctest -R "^(governance\.r6_journal_(resume|torn_record|atomic)|evidence\.run_all_|evidence\.run_preflight)"`.

Expected on the commit before the code: `evidence.run_all_resume_registered` fails with RRR-001 and RRR-002 (the resume isn't
refused, files change), RRR-003 (`--bin-root` isn't refused; `--dev-bin` names one file only) and RRR-004 (`--bin-root`
changes files). RRR-020 to RRR-022 pass.
