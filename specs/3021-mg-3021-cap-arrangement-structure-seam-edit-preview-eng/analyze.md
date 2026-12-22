# Specification Analysis Report: MG-3021

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| U1 | Underspecification | LOW | spec FR-003 | When the approach pitch equals the note's pitch, only the length can change; the rule allows this (pitch count 0) | none |
| I1 | Inconsistency | LOW | spec "length" / data model "length" / contract "length" | Consistent; the Note field is called duration in code only | none |
| S1 | Scope | LOW | source ask (perceived fit, template reuse) | Named out of scope in Assumptions with reasons | none |

Coverage: FR-001 T002; FR-002 T003; FR-003 T003; FR-004 T003; FR-005 T003; FR-006 T004 (settings rule); FR-007 T003,
T004; FR-008 T003, T004; FR-009 T004, T005; FR-010 T007, T008; SC-001 T005; SC-002 T005; SC-003 T008; SC-004 T005.
10 FR, 4 SC, 10 tasks, coverage 100%, 0 critical, 0 duplicates, 0 ambiguities.
Constitution: mg_core module without Qt; offline; generic devices, no copied material; no seam metric read. Proceed.
