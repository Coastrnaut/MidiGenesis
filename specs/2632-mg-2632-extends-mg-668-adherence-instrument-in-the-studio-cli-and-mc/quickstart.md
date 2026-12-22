# Quickstart: MG-2632

Build `mg_core_tests` through the build token; run
`ctest --preset agent-ninja-release -R "^(backlog\.r8_359\.ac02|cli\.r6_studio_adherence|mcp\.r6_evaluate_adherence|core\.r6_adherence_planted|core\.r6_studio_catalog_schema|governance\.r6_studio_catalog_docs)$"`.
Expected: all pass; with the baseline call removed, `backlog.r8_359.ac02` fails (planted fault). See [contracts/baseline.md](contracts/baseline.md).
