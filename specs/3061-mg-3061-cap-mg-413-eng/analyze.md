# Specification Analysis Report: MG-3061

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| T1 | Terminology | LOW | spec FR-002 "report no change"; tasks T002 | The report is the editor's `activeTrackShown` signal; the spec says "reported" in words | none; plan names the signal |
| E1 | Coverage | LOW | FR-005 | A constraint (no new key or action), met by having no task that adds one | none |

Coverage: FR-001 T002; FR-002 T002; FR-003 T002; FR-004 T003; FR-005 by construction; SC-001 T002; SC-002 T003;
SC-003 T002. 5 FR, 3 SC, 5 tasks, coverage 100%, 0 critical, 0 duplicates, 0 ambiguities.
Constitution: test-only change in the Qt studio suite; mg_core untouched; offline. Proceed to implement.
