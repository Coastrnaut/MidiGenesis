# Analysis: MG-1711 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| U1 | Underspecification | MEDIUM | spec.md FR-001 | `song.compose_draft` also needs candidate.write and is refused without the grant, yet would stay listed; the story ("only sees the tools it may use") covers it | Hide it with song.propose; name it in FR-001, the contract and T003/T005 |
| C1 | Coverage | LOW | FR-004 | midigenesis_mcp unchanged is covered by the default-empty option and the existing interop goldens, not by the new test | Note in tasks T007 (run `^mcp\.`) |

Coverage: FR-001 T001-T005; FR-002 T005; FR-003 T005; FR-004 T001, T007. 4 of 4 requirements covered, 8 tasks. Constitution: no conflict. Critical 0.

Remediation U1 applied to spec, contract and tasks right after this analysis (before implement).
