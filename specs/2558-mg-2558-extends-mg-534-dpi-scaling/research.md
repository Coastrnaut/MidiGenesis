# Research: MG-2558

## R1 Fractional-scale clicks
- Decision: send `QMouseEvent`s with exact fractional logical positions at device pixel centres, `(d + 0.5) / scale`, for d in the 3 device pixels before and after the boundary; plus one QTest click at the boundary's integer logical position.
- Rationale: QTest clicks use integer logical points, so a test with them alone never reaches the fractional positions a real 125 % pointer gives.
- Alternatives: native input injection (not offscreen); integer clicks only (misses the case).

## R2 Tie rule
- Decision: half-open spans; the boundary point belongs to the later note. Layered roll: floor to the logical pixel, rectangles `[x, x + w)`, later items first (MG-407). Legacy roll: `left <= x < right`.
- Alternatives: nearest note centre (unpredictable with mixed lengths); earlier note wins (contradicts the layered roll).

## R3 Elided names
- Decision: a spoken name ending in U+2026 (or "...") while the control's caption or tooltip holds a longer text that begins with the name's prefix is a defect `name.elided`.
- Rationale: names derived from cut captions lose words at large scales.

## R4 Dense song on the piano roll screen
- Decision: `Workspace::Edit` of the Studio 2.0 shell, 1280 x 800, docks of that page raised in turn, MG-534's `clipFindings` and `clipScannedCount`.
