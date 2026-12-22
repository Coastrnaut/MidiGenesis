# Data Model: MG-2560

## WalkRow (test report only, not stored)
- theme: light | dark | high-contrast
- textScale: default | largest
- object: widget object name (class plus parent object name when unnamed)
- foreground, background: #RRGGBB after blending
- sizeClass: normal | large (large = at least 18 pt, or at least 14 pt and bold)
- ratio (unrounded), target (4.5 or 3.0), pass, exempt (disabled text)

## SurfaceEntry (review document table row)
- id: catalogue id of kind page | dock | panel | dialog; must exist in resources/ux/ia-catalogue.json; listed once
- scripts: one or more of NRn, HCn, AXn, each a `###` heading in the document; OR outOfScope: a non-empty one-line reason
- Rule: an entry not covered by NR1..NR5 or HC1..HC3 (added since MG-540) needs at least one NR, one HC and one AX script, or a reason.
