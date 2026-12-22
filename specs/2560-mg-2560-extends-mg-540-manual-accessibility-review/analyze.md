# Specification Analysis Report: MG-2560

Run: 2026-12-22, after speckit-tasks.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | MEDIUM | spec.md US2 Independent Test vs FR-004 | "docks, Review sections, dialogs" differs from the kinds page, dock, panel, dialog used by FR-004 and the contract | Use the four catalogue kinds |
| C1 | Constitution | MEDIUM | tasks.md T006 | Changing a design token could change historical fixture hashes without saying so (CLAUDE.md: preserve hashes or change versions explicitly) | Prefer widget style fixes; state any token or hash change explicitly |
| U1 | Underspecification | LOW | tasks.md PF-2 | "walk scoped to a hidden page" did not say how a test makes a walk empty | Run the helper over an empty hidden widget |

**Coverage**: FR-001 T004, T005; FR-002 T005; FR-003 T004, T005; FR-004 T008, T009; FR-005 T010; FR-006 T007, T008; FR-007 T009, T012; FR-008 T008 (no URL), T009; FR-009 T004. SC-001 T004-T006; SC-002 T008, T009; SC-003 T010; SC-004 T012; SC-005 PF-1..4. Coverage 100%.

**Constitution**: no unresolved conflict (Qt-free core untouched; no downloads; no human results; no new tracked doc).

**Metrics**: 9 FR, 5 SC, 14 tasks, coverage 100%, ambiguities 0 after fixes, duplications 0, critical 0.

## Resolution (applied)
- I1: the US2 independent test now names the four kinds.
- C1: T006 prefers style-sheet fixes and requires an explicit token or hash note.
- U1: PF-2 now uses an empty hidden widget.
Re-check: 0 open findings.
