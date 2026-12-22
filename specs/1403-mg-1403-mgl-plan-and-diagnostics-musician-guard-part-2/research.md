# Research: MG-1403 no-effect warnings

## Where DENSITY acts
- Decision: DENSITY acts only on ENGINE material (an arrangement cell with an engine, not muted).
- Rationale: src/mgl/compiler.cpp applies `cell.density` (thinByDensity) only to the engine run of a cell; theme,
  phrase and anchor cells are tiled without it. The arrangement (src/mgl/arrangement.cpp) sets `cell.density` to the
  IN override when present, else the track value.
- Alternatives: also warn DENSITY 1 (keeps every note): rejected, it is a common way to restore a full part in an IN
  block and would add warnings to shipped plans.

## Where ENERGY acts
- Decision: a section ENERGY acts when an unmuted cell plays in some occurrence of the section or a PATCH range
  overlaps its bars. Neutral energy (0.5 alone, or a 0.5 TO 0.5 ramp, which the existing rule already reports) is not
  warned here.
- Rationale: ENERGY scales note velocities in the section and, with ARRANGE ENERGY, the arrangement; both need notes
  there. Counting any overlapping PATCH range (not only added notes) keeps the rule conservative.
- Alternatives: measuring by compiling with and without the directive (MG-3833 direction effects): rejected for
  validate, it is a report-only analysis that compiles twice per direction.

## Surfaces
- Decision: add the rules to `directiveNoEffectDiagnostics`; lint.cpp maps them to `lint.directive.no_effect` and the
  compiler to `mgl.compile.no_effect`.
- Rationale: one analysis for every surface (MG-637).

## Planted fault
- Decision: the test proves each warned directive is dead (compiling the plan without it gives identical notes) and
  that acting directives give no warning; with the rules removed the checks for the 5 warnings fail.
