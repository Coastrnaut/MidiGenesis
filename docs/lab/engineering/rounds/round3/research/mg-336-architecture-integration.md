# MG-336 Architecture integration: research note

Feature: verify edit paths and dependency boundaries of the Round 3 workspace. Spec:
specs/336-mg-336-architecture-integration/. Decisions: ADR R3-0001 (one authority), ADR 0008 (checked boundaries).

| Source | Claim used (paraphrase) | Decision | Test |
|---|---|---|---|
| S596 Thoughtworks Technology Radar, Architectural fitness function | Fitness functions give an objective, automated check of architectural characteristics and can be ordinary tests run continuously | One-authority and boundary properties are enforced by checks that run in every gate: new architecture rules (ADR 0008) and the edit-path inventory check | tests/scripts/test_arch_check.py; tests/scripts/test_edit_paths_check.py |

Internal evidence: MG-578 `governance.round3_migration` (MG-001..MG-301 preserved against 2aa68f9), MG-137
`governance.baseline_integrity`, and the full Release and core-only CTest runs recorded in .autonomy/evidence/MG-336/.

Limits: the checks are static (text and build-graph level); a path that writes through an unlisted indirection would
need a new rule. Tests and test tools are outside the rules by design.
