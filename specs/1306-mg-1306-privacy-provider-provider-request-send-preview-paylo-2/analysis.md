# Analysis: MG-1306 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | HIGH | plan Design 2 vs spec FR-001 | The plan kept a chord spanning a withheld and a shared bar, so a chord for a withheld bar was sent | FR-004, plan, contract and T004: an overlapping chord is withheld whole; plant H6 |
| A1 | Ambiguity | MEDIUM | FR-002, data-model `bars` | One "<a>-<b>" range over non-contiguous withheld bars claims shared bars are withheld | Bars written as contiguous runs ("2-4, 7"); plant H7 |
| I2 | Inconsistency | MEDIUM | SC-003 vs edge case "name in the title" | A title holding the word would fail "0 times" though the title follows its own toggle | SC-003 scoped to songs whose title and other names lack the word; T007 note |
| C1 | Coverage | LOW | FR-009 | No task, by design (summary path unchanged) | None needed |
| C2 | Coverage | LOW | Edge case "every selected track private" | Covered by the existing MG-488 refusal and its tests | None needed |

Coverage: FR-001..009 and SC-001..005 each map to at least one task (FR-009 by design without one). 15 tasks.
Constitution: Qt-free core, no provider calls, replay unchanged, no metric rows; no conflict. Critical issues: 0.
