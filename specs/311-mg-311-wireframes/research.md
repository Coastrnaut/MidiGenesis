# Research: MG-311 Wireframes

## R1 SVG structure (S387)
- Decision: outermost `svg` with `width`, `height` and `viewBox="0 0 W H"` equal to the target size; first child `title` with the conceptual label; `desc` with a one-line summary.
- Rationale: width/height give intrinsic size and viewBox allows scaling (S387); title and desc are permitted descriptive children.
- Alternatives: PNG mockups (not diffable, look like screenshots); HTML prototypes (imply built UI).

## R2 Readability targets (S388)
- Decision: text at least 12 px; neutral greys with text contrast at least 4.5:1 against its fill; status in text plus shape; controls drawn at least 24 px high.
- Rationale: WCAG 2.2 contrast and target-size minimums as design targets; MG-312 applies the real token checks.

## R3 Views and layout (S382, MG-309)
- Decision: workspace tabs and level toggle in the header, regions per MG-309; 1280 collapses bottom region to tabs.
- Rationale: views over one song with keyboard switching (S382); IA region map.

## R4 Rendering approach
- Decision: renderer is deterministic (fixed number formatting, sorted attributes); checker re-renders in memory and compares bytes.
- Alternatives: allow hand edits of SVGs (drift), visual diff (needs a rasterizer, not available offline in the stdlib).
