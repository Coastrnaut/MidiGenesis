# Specification Analysis Report: MG-2585

Run: 2026-12-22, after speckit-tasks.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | MEDIUM | spec.md SC-002 vs tasks.md T006 | SC-002 says every catalogued panel shows the five fields, but the test looked at three panels | Loop over every dock with a help header for the five lines; keep Escape on three panels |
| E1 | Coverage | MEDIUM | spec.md FR-007, tasks.md T013 | Unchanged behaviour of the existing panel-help slots was not tied to a task (the Section inspector's rule changes kind and the Session tab leaves "Never") | State in T013 that the existing slots pass unchanged and why (new kinds need no reason; the empty-song text remains) |
| C1 | Coverage | LOW | Clarifications (popup closes on a click elsewhere) | Not tested | Accepted: that is the toolkit's standard popup behaviour; Escape (the accessibility path) is tested |

**Coverage**: FR-001 T002-T005; FR-002 T006, T007; FR-003 T006, T007; FR-004 T008, T009; FR-005 T010; FR-006 T010; FR-007 T013; FR-008 PF-1..PF-6 in T004, T006, T008, T010; FR-009 no shortcut task needed (none added), tests offline. SC-001 T004; SC-002 T006; SC-003 T008; SC-004 T010; SC-005 PF list. Coverage 100%.

**Constitution**: Qt-free helper in mg_core; accessibility (Escape focus, accessible name); no menu or shortcut change. No conflict.

**Metrics**: 9 FR, 5 SC, 13 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0.

## Resolution (applied)
I1 and E1 fixed in tasks.md; C1 accepted with the reason above. Re-check: 0 open findings.
