# Outside converge: MG-3009
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (13)
Skill result: tasks_appended (Phase 6, T013..T014)

The feature is not implemented at fc642405e1. spec.md says "Status: Draft (spec-ahead: specify..tasks and analyze only)"
and no task is ticked. Evidence: no file under src/, include/ or tests/ contains `PickupRule`, `pickupsMoved`,
`Audition &refrain`, `sectionEditAuditionRefrain` or `cap_3009`; ctest-fc64-names.tsv has neither
`backlog.cap_3009.ac01_pickup_and_return_kept` nor `backlog.cap_3009.ac01_refrain_auditioned`. The existing MG-437 /
MG-1160 section edit (src/arrange/section_edit.cpp, Section inspector src/gui/section_edit_panel.cpp) keeps today's
by-onset pickup behaviour.

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | none: no LeadsInto rule in src/arrange/section_edit.cpp | not reached | backlog.cap_3009.ac01_pickup_and_return_kept not registered | not in the gate | none | none | missing |
| FR-002 | none | not reached | not registered | not in the gate | none | none | missing |
| FR-003 | none: no pickup notices in the preview | not reached | not registered | not in the gate | planned "pickup into 'chorus' moves with it" | none | missing |
| FR-004 | none for pickups (existing locked refusal covers moved notes only) | not reached | not registered | not in the gate | existing locked-change message | none | missing |
| FR-005 | today's behaviour is the only behaviour (no new field), so callers without the field are trivially unchanged; but the request field and the inspector default do not exist | not reached | not registered | not in the gate | none | none | missing |
| FR-006 | none: no button in src/gui/section_edit_panel.cpp | not reached | backlog.cap_3009.ac01_refrain_auditioned not registered | not in the gate | planned "Audition &refrain" | none | missing |
| FR-007 | none | not reached | not registered | not in the gate | planned "Audition out of date" | none | missing |
| FR-008 | none | not reached | not registered | not in the gate | planned "No refrain in this song" | none | missing |
| FR-009 | n/a (process): applies to tests not yet written | n/a | - | - | none | n/a | - |
| SC-001 | as FR-001 | not reached | not registered | not in the gate | none | none | missing |
| SC-002 | as FR-002 | not reached | not registered | not in the gate | none | none | missing |
| SC-003 | byte-identity replay not written | not reached | not registered | not in the gate | none | none | missing |
| SC-004 | as FR-006/FR-007 | not reached | not registered | not in the gate | none | none | missing |
| SC-005 | planted PF-1..PF-4 not written | not reached | not registered | not in the gate | none | none | missing |

## Gaps
1. FR-001: pickup into the moved/duplicated section is not carried (src/arrange/section_edit.cpp has no LeadsInto rule). [wrong-notes]
2. FR-002: return-point pickup rule absent. [wrong-notes]
3. FR-003: preview does not name pickups or the bar-1 drop.
4. FR-004: pickup-specific lock check absent.
5. FR-005: request field and inspector default absent.
6. FR-006: no "Audition &refrain" button.
7. FR-007: no out-of-date cancellation.
8. FR-008: no disabled reasons.
9. SC-001: not measured.
10. SC-002: not measured.
11. SC-003: not measured.
12. SC-004: not measured.
13. SC-005: no planted runs.
The [wrong-notes] flag on 1-2 is the existing behaviour the feature was to fix (a moved chorus loses its lead-in and a
stray lead-in stays behind); this feature adds no new wrong-notes risk.
