# Research: MG-532 Noncolor cues

## Decision 1: Audit structure first, pixels second
- **Decision**: A structural audit (outline, pattern, text per state) plus a rendered check under simulated vision.
- **Rationale**: WCAG 1.4.1 (S427) asks that colour is not the only visual means of conveying information; the structural audit names the noncolour cue, the rendered check shows it survives the actual painter.
- **Alternatives**: Rendered check only (rejected: does not say which cue carries the difference); manual screenshots (rejected: not repeatable).

## Decision 2: Simulation model
- **Decision**: Machado et al. (2009) at severity 1.0 (S391), the model the MG-410 palette check already uses (`roll::labView`), plus CIE L* greyscale.
- **Rationale**: One model across the product; dichromacy is the hardest case for hue cues.
- **Alternatives**: Brettel/Viénot (not registered; would introduce a second model).

## Decision 3: Same colour per surface on the board
- **Decision**: All tiles of a surface share one track colour.
- **Rationale**: Then only noncolour cues can separate states: a strict test of FR-004.

## Sources
- S391 Machado, Oliveira, Fernandes (2009), IEEE TVCG 15(6), DOI 10.1109/TVCG.2009.113.
- S427 Understanding SC 1.4.1 Use of Color (WCAG 2.2).
