# Quickstart: MG-5366

1. Build `mg_core_tests`, `mg_evidence`, `mg_evidence_poll`, `mg_repo_check`, `midigenesis`, `midigenesis_studio_core`.
2. `ctest -R "^evidence\.run_all_resume"`: both tests pass. Made-up folders only.
3. The resume contracts that must not change: `ctest -R "^(governance\.r6_journal_(resume|torn_record|atomic)|evidence\.run_all_|evidence\.run_preflight)"`.

Expected on the commit before the code: `evidence.run_all_resume_kind` fails with RRK-001..RRK-004 (the resume isn't
refused, files are gone or replaced) and RRK-010 (no kind in the journal). RRK-020..RRK-024 (own kind) pass.
