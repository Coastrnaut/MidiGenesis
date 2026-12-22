# Analysis: MG-1374

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| C1 | Coverage | MEDIUM | spec FR-006 vs tasks T010 | the old-route half of FR-006 (records without the field) had no task | T010 asserts a Provenance without sent limits serialises byte-identically (fixed) |
| I1 | Inconsistency | LOW | spec FR-009 vs contracts/role-limits.md | the 16-per-turn term was in the contract only | FR-009 names it (fixed) |
| U1 | Underspecification | LOW | tasks T005 | "staged proposals" did not say where they are read | T005 reads them through the RoleToolSession's proposal list (fixed) |
| U2 | Underspecification | LOW | tasks T013 | in a capped session the stored `reservedInputTokens` becomes the bound, so the MG-463 view shows a larger reserved estimate | intended (FR-008); no change |

Coverage: 13 FR, 5 SC, 18 tasks; every FR and SC has at least one task (FR-001..003 → T005-T006; FR-004..007 → T007-T010;
FR-008..012 → T011-T015; FR-013 → T005, T010, T015; SC-001..005 → T005, T010, T015). Constitution: clean (Qt-free core,
nothing sent, no resend or switch, no migration, fixtures added not rewritten). Critical: 0. Duplications: 0.
Ambiguities: 0. After the fixes: 0 open findings.
