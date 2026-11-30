# /speckit-analyze report: MG-299 (2026-11-30, read-only pass)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| F1 | Inconsistency | MEDIUM | spec.md FR-003; data-model.md Claim.forbidden_patterns | FR-003 requires forbidden patterns for every not-shipped claim; data-model exempts `service: true` claims (API services have no files) | Amend FR-003 with the service exemption |
| U1 | Underspecification | LOW | spec.md FR-009 | "component family" not enumerated in the spec | Families defined in plan/checker (Qt, FFmpeg, SQLite, VC++ runtime); acceptable |
| C1 | Coverage | LOW | spec.md FR-014; tasks T017/T019 | check_package.py has no own CTest; regression shown by the staged run (T018) | Accept; T018 exercises it |

Coverage: FR-001 T005,T007,T008; FR-002 T005,T008; FR-003 T005,T008; FR-004 T006,T008; FR-005 T008; FR-006 T009;
FR-007 T009; FR-008 T010; FR-009 T009,T011; FR-010 T011,T012; FR-011 T006,T013; FR-012 T002-T004,T008; FR-013 T005,T007,T011;
FR-014 T017-T019. SC-001..SC-005: T008,T002,T018,T006,T013.

Constitution alignment: no issues (V red phase T004; VI pending clean install; VII holds via open owner decisions).
Unmapped tasks: none (T001, T014-T016 are setup/polish).

Metrics: 14 FR + 5 SC, 19 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.
Next: proceed to implement; apply F1 (spec wording) in the implement phase.
