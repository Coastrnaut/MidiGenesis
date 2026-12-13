# Analysis: MG-1518

Every requirement has a task: FR-001 to FR-004 and FR-006 T001 to T003, FR-005 T004 and T005; SC-001 and SC-002 are checked by T001 and by the
existing fixed hashes. No conflict with the constitution.

| Id | Severity | Finding | Result |
|----|----------|---------|--------|
| A1 | Medium | The texts for the AI still say that VOICING is not heard. | Changed once for all new words of the group by the agent that owns those files; listed in the report. |
| A2 | Low | Lint judges a plan without playing it, so it cannot see a range that is too narrow. | Compiling says it; lint says only that no chord part plays the harmony. |

## Second analysis 2026-12-13

The first analysis was made before the code and in one go with the other steps, so it was made again, with the code at hand.

| Id | Severity | Finding | Result |
|----|----------|---------|--------|
| E1 | High | T005 missed one place that expects the old warning: the sample for lint.directive.no_effect in src/mgl/diagnostic_census.cpp has a chord track, so it would no longer warn. | New task. |
| E2 | Medium | No test holds a locked note or a cadence against the voicing (FR-006). | New task. |

6 of 6 requirements have a task; FR-006 has no test of its own. No conflict with the constitution.

Reader's findings, 2026-12-13: the changed sound was announced nowhere, a replay could call the builds the same, and the check of AI plans still asked
to leave VOICING out. FR-007 to FR-010 and T011 to T019 were added before the code.
