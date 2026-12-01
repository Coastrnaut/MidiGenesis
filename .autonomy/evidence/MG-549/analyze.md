# MG-549 /speckit-analyze report (2026-12-01)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| U1 | Underspecification | MEDIUM | spec FR-005 | The roll's accessible description already includes the rendering path text (MG-429); FR-005 is existing behaviour | Keep FR-005 as a regression check in test_render_fallback |
| C1 | Coverage | LOW | checklist CHK012 | Fallback during an open pick list or proposal preview is not a separate requirement | Covered implicitly (overlays and pick list live in the roll); MG-429 test already keeps a proposal preview across loss |
| A1 | Ambiguity | LOW | SC-002 | "within one check interval plus event delivery" | Test waits up to 3 s (2 s interval + margin) |

Coverage: FR-001..005, SC-001..003 -> T002/T003/T005..T008 (100%). Constitution: no conflict (core Qt-free, test-first, simulated evidence labelled). Critical 0, high 0. Proceed.
