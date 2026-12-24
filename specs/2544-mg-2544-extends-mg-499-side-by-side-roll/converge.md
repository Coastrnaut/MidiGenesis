# Outside converge: MG-2544

- date 2026-12-24
- commit fc642405e1
- batch batch-01
- outcome gaps (11)

Nothing of this feature is built at fc642405e1. The side-by-side panel (src/gui/side_by_side_panel.h/.cpp, reached from
the Compare dock, src/gui/compare_dock.cpp:68-73) has no section choice, no stored-version list, no `sectionVersions`,
`showSectionVersion` or `refreshSections`; no text "Section", "Stored versions of this section", "No stored versions for
this section." or "made on an older version of the song" exists anywhere under src/ or tests/. `backlog.r8_271.ac01` is not
registered (tests/qt/CMakeLists.txt has no r8_271) and is absent from the gate's test list. The ledger shows MG-2544
`state: pending`, `phase: Backlog`, `attempts: 0`, notes "Backlog only: nothing built" (read only). All task boxes
T001-T007 are `[ ]`. Existing gate tests of the panel: test_side_by_side_panel (tier_gate, Passed) and test_review_hub
(tier_gate, Passed), both MG-499 behaviour only.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 | not reached: no section combo or list in side_by_side_panel.cpp | none (backlog.r8_271.ac01 not registered) | "Section", "Stored versions of this section"; absent | yes |
| FR-002 | not reached: no listing rule | none | n/a | yes |
| FR-003 | not reached | none | "(made on an older version of the song)"; absent | yes |
| FR-004 | not reached: no row activation | none | n/a | yes |
| FR-005 | not reached | none | n/a | yes |
| FR-006 | n/a (test requirement): test slot `sectionVersions` missing from tests/gui/test_side_by_side_panel.cpp | none | n/a | yes |
| FR-007 | not reached | none | "Read only. Approve this version from the proposals list."; absent | yes |
| FR-008 | not reached | none | accessible names absent | yes |
| SC-001 | not reached | none | n/a | yes |
| SC-002 | not reached | none | n/a | yes |
| SC-003 | not reached | none | n/a | yes |

## Gaps

1. The whole feature is missing (FR-001..FR-008, SC-001..SC-003): listing rule, panel controls and the
   `backlog.r8_271.ac01` test. Tasks T008-T010 appended (Phase 5: Convergence); they restate the open T002-T007.
   It can't be recorded from gate 2. Nothing touches money or privacy. FR-005 (listing must not change the song) is
   a lost-work guard to keep when it is built; at this commit no code can change anything.
