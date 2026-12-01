# /speckit-analyze MG-470 (2026-12-01)

| ID | Category | Severity | Location | Summary | Recommendation |
|---|---|---|---|---|---|
| U1 | Underspecification | MEDIUM | spec Edge Cases "song changes: old selections are not reused" | no task asserts a refresh after a song change | the strip re-reads on `StudioDocument::changed`; the shared selection's own staleness checks (MG-435 fingerprint) guard reuse; recorded as covered by MG-435 tests |
| I1 | Inconsistency | LOW | plan "markers fixed 24 px" vs contract h = 20 | marker height follows the lane (20 px) | WCAG 2.5.8 spacing exception applies (lanes are 24 px apart); stated in the research note |
| C1 | Coverage | LOW | FR-002 "scrolls and zooms with the timeline" | GUI test sets one viewport | geometry is a pure function of the viewport (core oracle); the strip repaints on `viewportChanged` |

Coverage: FR-001 T004,T005; FR-002 T004,T005,T009; FR-003 T004,T006,T007; FR-004 T006,T007,T008; FR-005 T004,T009;
FR-006 T008,T009; FR-007 T004,T008. SC-001 T006; SC-002 T006,T008; SC-003 T004,T008; SC-004 T008.
7 FR + 4 SC; 11 tasks; coverage 100%; critical 0; high 0.
Constitution: the selection is view state (no revision); read-only stores; no network.
