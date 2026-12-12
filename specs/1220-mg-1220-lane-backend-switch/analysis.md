# Specification Analysis Report: MG-1220

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| F1 | Inconsistency | LOW | spec FR-002..FR-006 vs contract order | Spec lists checks by topic; the contract fixes the run order (FR-009 points to it) | none |
| U1 | Underspecification | LOW | spec Assumptions | Existing lane drivers do not yet write `spend_refusal`/`protocol_sha256` lines | per-lane driver work under its protocol; named in Assumptions and the runbook (MG-1224) |
| D1 | Dependency | MEDIUM | plan, tasks | MG-1215 not built; seam `rerun_args` | divergence note recorded; re-check when MG-1215 merges |

**Coverage**

| Requirement | Tasks |
|---|---|
| FR-001, FR-007 | T001, T003, T005 |
| FR-002..FR-006 | T002, T003, T008 |
| FR-008 | T006, T007 |
| FR-009 | T008 |
| FR-010 | by construction (no process, env or network API used); T003 |
| FR-011 | T004 |
| SC-001 | T005 |
| SC-002 | T008 |
| SC-003 | T007 |

**Constitution**: no issue (offline, no silent fallback: the switch is explicit and logged).
**Unmapped**: T010 (governance upkeep).

**Metrics**: 11 FR + 3 SC, 10 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.

**Next**: `/speckit-implement`.
