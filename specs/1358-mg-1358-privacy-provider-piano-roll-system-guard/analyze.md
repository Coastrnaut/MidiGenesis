# Analysis: MG-1358 (speckit-analyze, 2026-12-19)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| U1 | Underspecification | LOW | tasks.md T003 | The relay check must sit before the loopback shortcut, else `localhost.run`-style names are judged by the loopback rule; T003 already says "before loopback/profile/allowlist rules" | Keep the order in implement; covered by the US2 test spellings |
| I1 | Inconsistency | LOW | spec.md SC-001 vs T006 | SC-001 counts 4 statuses; T006 lists them | None |

Coverage: FR-001 T004/T006; FR-002 T004; FR-003 T005; FR-004 T003; FR-005 T004/T006/T008 (planted); FR-006 T006;
SC-001..003 T006/T008. 6/6 FR and 3/3 SC covered; 8 tasks; 0 ambiguities; 0 duplicates; 0 critical.
Constitution: no conflict (Qt-free core untouched; offline and no-resend rules tightened).
