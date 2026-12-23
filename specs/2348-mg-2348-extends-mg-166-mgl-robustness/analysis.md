# Analysis: MG-2348

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| A1 | Inconsistency | MEDIUM | tasks.md touched areas | Named a nonexistent `core.r6_mgl_fuzz.*`; the MG-166 campaign is `cli.mgl_fuzz_corpus` | Now named under `cli\.mgl.*` |
| A2 | Underspecification | MEDIUM | tasks.md T004, plan.md | Call sites of `tooDeep` given wrongly (:443) and theme calls not located | Four call sites :295, :306, :417, :430 |
| A3 | Ambiguity | LOW | tasks.md F5 | Fault description mixed the lexer test into a motif code check | Reworded to the ac02 code check |

Checked: `path_` holds both theme and phrase nodes (used by `cycle()` :199-222), so the chain start is available for
theme chains (FR-003); fixtures named in SC-003 pin codes and positions only (no hint or message text).

## Coverage

| Requirement | Tasks |
|-------------|-------|
| FR-001 | T001, T003 |
| FR-002 | T001 (other.mgl), T003 |
| FR-003 | T001 (chain70, theme_chain70), T004 |
| FR-004 | T001 (chain64), T004 |
| FR-005 | T006 (fixtures unchanged, touched areas) |
| FR-006 | T002 (text and --json), T006 (`unit.r6_mcp_validate_matches_cli`) |
| SC-001..SC-003 | T002, T005, T006 |

Constitution: Qt-free core, offline, no grammar, prompt or stored-format change. Requirements 9, tasks 6, coverage 100%.
Open after fixes: 0.
