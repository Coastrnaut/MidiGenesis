# MG-544 speckit-analyze report (2026-12-01)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | spec Clarifications (raster timing) vs plan | Raster frame time includes `QWidget::render` only; a real widget repaint also composites into the backing store, which is excluded like presentation | Name this exclusion in the summary |
| C1 | Coverage | LOW | spec Edge Cases (loaded host) | No task computes a "loaded" label for this report | Covered by T007 metadata (load_before/after, loaded_host) |
| F1 | Inconsistency | LOW | data-model vs contract | Contract says --record requires frames >= 120; data model is silent | Accept (checker rule) |

Coverage: FR-001 T005; FR-002 T005; FR-003 T002/T005; FR-004 T007; FR-005 T002-T004; FR-006 T008; FR-007 T005/T010;
FR-008 T009. SC-001 T009/T004; SC-002 T002; SC-003 T009; SC-004 T010.

Constitution: no conflicts. Metrics: 8 FR + 4 SC; 10 tasks; coverage 100%; critical 0; high 0. Proceed.
