# Specification Analysis Report: MG-1352

Checked spec.md, plan.md, tasks.md, research.md, data-model.md and contracts/ against the constitution and the real
wire-log writer (tests/tools/real_validation.cpp:1255..1293, src/ai/provider/provider.cpp, resilience.cpp).

| ID | Category | Severity | Location(s) | Summary | Fix applied |
|----|----------|----------|-------------|---------|-------------|
| U1 | Underspecification | MEDIUM | spec.md Edge Cases, research R3, T004 | The client writes `stop_reason` on every result, empty on most failures; the "unknown stop reason" rule would have flagged every failure. | Empty is not unknown; an empty value on an answered request is `output_problem` (`empty_stop_reason`); only a missing field takes the old route. |
| U2 | Privacy | MEDIUM | FR-006, T007 | Result lines carry a redacted `failure_message`; the report rule did not name it. | FR-006 and T007 exclude it explicitly. |
| I1 | Inconsistency | LOW | contracts/refusal-classes.md | Example text showed one `uncertain` song but zero `uncertain` requests. | Example corrected. |
| C1 | Coverage | LOW | research R3 | Truncation arrives as kind `limit_exceeded`; class order must check the code first. | Noted in research R3; T004 already checks the code before the kinds. |

Coverage: FR-001..FR-009 and SC-001..SC-004 each map to at least one task (FR-001..003 → T002/T004/T005; FR-004/005/006
→ T007/T008; FR-007/009, SC-004 → T002, T009 (`governance.r7_evidence_no_qt`); FR-008 → T002/T008). 10 tasks, coverage
100%, 0 duplications, 0 constitution conflicts, 0 critical issues. All findings fixed; ready for implement by a build
agent.
