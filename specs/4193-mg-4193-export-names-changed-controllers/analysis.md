# Analysis: MG-4193 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| A1 | Underspecification | HIGH | tasks T010 | the base SHA was made from `good.mgproj` to `good.mid` in the working folder; a different file name or an absolute path could change the bytes if the export writes either | T010 copies the fixture to WORK/good.mgproj and runs `export good.mgproj --out good.mid` in WORK |
| A2 | Coverage | MEDIUM | plan step 4, src/cli/studio/studio_album_export.cpp:424 | the album export reads describe() only, so it would not show the limit lines (FR-003); its songs come from the workspace, which refuses such values, so the list is empty there | T005 also pushes limitLines() there |
| A3 | Coverage | LOW | SC-003 | existing export tests might hold a song with an out-of-range value (they would now see 127 instead of the cut) | regex covers the export tests; checked in T013 |

Coverage: FR-001 T003, T007; FR-002 T004; FR-003 T005; FR-004 T009, T010; FR-005 T004, T008; FR-006 T006; SC-001 T006, T010; SC-002 T010; SC-003 T013. 6 FR + 3 SC, 13 tasks, 100%. Constitution: no conflict. Critical 0.
