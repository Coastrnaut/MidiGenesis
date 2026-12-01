# Research: MG-410 Track palette

## R1 Non-colour cues

- **Decision**: track identity by label (track number) and pattern; note state by outline style and label text
  (badges "L", "+", "x"; parentheses for context notes); removal also cross-hatched.
- **Rationale**: WCAG 1.4.1 requires that colour is not the only visual means of conveying information or
  distinguishing an element; sufficient techniques include colour plus pattern and colour plus text (S427, S388).
- **Alternatives**: relying on lightness differences of 3:1 between colours - not possible for 12 categorical
  colours; icons drawn as images - deferred to the shell (MG-312 icons exist for status, not per note).

## R2 Contrast and simulation

- **Decision**: reuse MG-312 formulas: WCAG 2.2 relative luminance and ratio (S388); Machado et al. 2009 severity
  1.0 matrices on linearised sRGB, CIELAB D65, ΔE76 (S391); thresholds 3:1 against canvases and ΔE >= 15.
- **Rationale**: the palette was designed against these exact checks (MG-312); re-implementing them in C++ lets the
  product validate custom colours, and comparing with the Python reference catches formula drift.
- **Alternatives**: APCA (not a W3C Recommendation); Brettel/Vienot simulation (different model; would disagree
  with the design check).

## R3 Label ink

- **Decision**: black or white, whichever has the higher contrast with the displayed fill.
- **Rationale**: computed minimum 4.59:1 over all palette colours, themes and context blends (alpha 96 over the
  canvas), versus 3.89:1 when using the dark theme's text token. Okabe and Ito advise not relying on colour alone and
  using labels (S390).

## R4 Embedding tokens

- **Decision**: CMake reads tokens.json as hex at configure time and writes a generated .cpp byte array into mg_core;
  `CMAKE_CONFIGURE_DEPENDS` re-runs configure when the file changes.
- **Alternatives**: runtime file load (deployment and failure path), compile-time string literal (MSVC literal size
  limits and escaping).
