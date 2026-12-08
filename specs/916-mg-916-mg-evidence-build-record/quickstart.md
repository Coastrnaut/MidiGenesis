# Quickstart: MG-916

1. Build Release through the build token (mg_evidence, mg_core_tests).
2. `mg_evidence build check record --root <planted repo> --json`: outcome as evidence.py.
3. `mg_evidence build freeze --check-only --commit main --root <planted repo> --json`: precondition verdict.
4. `mg_core_tests r6_studio_catalog_check cli_reference docs/lab/engineering/rounds/round6/evidence-release/cli.md`:
   OK when cli.md is current.
5. `ctest --preset agent-ninja-release -R "^(evidence\.r7_build_record|governance\.r6_evidence_build_record)$"`.
