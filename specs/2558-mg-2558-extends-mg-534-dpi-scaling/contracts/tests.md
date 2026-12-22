# Contract: tests (product-facing names)

| Test | Slot | Scale | Pass |
|------|------|-------|------|
| backlog.r8_285.ac01, _125, _150, _200 | denseRollScreen | 1, 1.25, 1.5, 2 | 0 clipped controls at font x1 and x1.5, > 20 judged, 16 tracks on the roll |
| backlog.r8_285.ac01_planted | denseRollScreenPlanted | 1 | planted small control on the Edit page caught; MG-534's legacy scan reports nothing |
| backlog.r8_285.ac02, _125, _150, _200 | namesAtScale | 1, 1.25, 1.5, 2 | 0 naming defects, 0 elided names over every page |
| backlog.r8_285.ac02_planted | namesAtScalePlanted | 1 | planted elided name caught; MG-529's scan reports nothing |
| backlog.r8_285.ac03 | boundaryClick | 1.25 | 12 of 12 clicks follow the tie rule |
| backlog.r8_285.ac03_planted | boundaryClickPlanted | 1.25 | the inclusive rule fails the oracle; MG-534's centre clicks pass on it |

Tie rule (also in `src/gui/pianoroll_raster.h` and `src/gui/editors.h`): a note covers the half-open span from its start to
its end; the pointer's logical position belongs to the note whose span contains it; at the exact boundary the later note.
