# Analysis: MG-3798

Run on 2026-12-20, after the tasks and before the code.

| Finding | Severity | Done |
|---|---|---|
| The plan said that a draft records the served name. The code stores the pinned one and drops the served one | high | spec FR-005, plan, research R4, data model, T011 and T012 corrected |
| The replies that carry an answer to a stored draft were in no task | high | added to T011 and the plan |
| The fail check for drafts described the wrong direction | medium | quickstart and SC-003 corrected |

Coverage: FR-001 and FR-002 T003, T004; FR-003 T005, T007 to T009; FR-004 T002, T005; FR-005 T010 to T012; FR-006 T010,
T011, T014; FR-007 T005, T014; FR-008 T006; FR-009 T007. SC-001 to SC-003 T015, SC-004 T014. No conflict with the
constitution.

## Fail checks (2026-12-21)

Each change was made, the program built and the test run; then the change was undone. Nothing of this was committed.

| Changed | Result |
|---|---|
| The studio text names only the served model | `ac02_studio_names_served_and_pinned` failed in all four answers |
| The check lets a missing served model pass | `ac03_every_output_carries_both` failed (planted record without a served model not reported) |
| The table of calls leaves out the pinned model | the same test failed (call line, configuration, two pinned models shown as one) |
| A draft writes the served model over the pinned one | `ac04_two_models_per_draft_provenance` failed (both columns lost their pinned model) |

The first wide run found one existing test, `core.provider_ops`, whose scripted answer named no model and so got the new
"not reported" mark. The scripted answer now names its model; the mark itself is covered by `ac03_every_output_carries_both`.

Converge (2026-12-21): 9 requirements, 4 success criteria and 12 scenarios checked against the code; no gap, no task added.
Batches of parallel roles store only the pinned name, because that path refuses every provider that is not a mock.
