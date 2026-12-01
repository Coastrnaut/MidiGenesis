# MG-545 speckit-analyze report (2026-12-01)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | plan (drag), spec FR-003 | Drag moves of +3 px with snapping may not change the note position on every move; the preview effect is "dragging", not "moved" | Keep "dragging" as the per-move effect; require a changed song only at commit |
| U2 | Underspecification | LOW | plan (commit) | The editor may commit through a pending autosave; "song bytes changed" is checked on the document, the durable row checks the revision | Accept |
| C1 | Coverage | LOW | spec Edge Cases (locks) | No lock fixture; a refusal fails the run | Accept (stress cases have no locks) |

Coverage: FR-001 T005; FR-002 T005; FR-003 T007; FR-004 T002/T005; FR-005 T002-T004/T008; FR-006 T005/T007; FR-007
T010. SC-001 T009/T004; SC-002 T009; SC-003 T007; SC-004 T010.

Constitution: no conflicts. Metrics: 7 FR + 4 SC; 10 tasks; coverage 100%; critical 0; high 0. Proceed.
