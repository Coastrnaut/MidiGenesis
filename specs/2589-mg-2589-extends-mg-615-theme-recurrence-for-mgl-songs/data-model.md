# Data model: MG-2589

| Entity | New field | Type | Rule |
|---|---|---|---|
| ThemeSection | withinRepeats | int | max(0, statements - 1) |
| ThemeResult | withinSectionRepeats | optional int | sum of section withinRepeats; empty when not checkable |
| ThemeResult | sectionsWithRepeats | optional int | sections with statements >= 2 |
| ThemeResult | crossSectionReturns | optional int | max(0, sections with statements >= 1, minus 1) |
| ThemeResult | crossSectionReturnShare | optional double | returns / (song sections - 1); empty for one section |
| ThemeCheckReport | mainWithinSectionRepeats, mainCrossSectionReturns | optional int | of the main theme; empty when not checkable or nothing checked |

Invariant: withinSectionRepeats + crossSectionReturns = total statements - 1 when total statements >= 1.
