# Data model: MG-2370

- `SectionOverride.themeTransforms`: ordered list of MG-153 transforms (TRANSPOSE n, DIATONIC n, INVERT pitch,
  RETROGRADE, AUGMENT r, DIMINISH r, FRAGMENT a..b); valid only with `theme`; empty by default. JSON key
  `theme_transforms` (array of the phrase-item transform objects); absent when empty. A transform list without THEME
  is a parse/validation error `mgl.sem.override` (existing code family), message "transforms need a THEME".
- `Cell.themeTransforms`: copied from the override when its THEME applies.
- Cell origin: `theme:<name>` or `phrase:<name>`, plus ` <transforms in written form>` when transforms are set.
- `MelodyCandidate.scoreBasis`: constant "model estimate, not listening".
