# Research: MG-2370

- Decision: reuse the phrase-item transform grammar for override THEME. Rationale: one transform vocabulary and one
  applier (`applyTransform`); writers already know `MAIN TRANSPOSE 5`. Alternative: a new `VARY` keyword — rejected
  (second vocabulary).
- Decision: apply transforms in the compiler at the cell, not by synthesising a hidden phrase. Rationale: a hidden
  phrase would appear in motif listings and in the theme-isolation reader (theme_isolation.h), i.e. a fork in all but
  name. Alternative rejected for that reason.
- Decision: the label is a constant field, not part of the rationale. Rationale: proposals are stored; changing the
  rationale would change new proposal bytes against goldens and confuse readers comparing stored and new texts.
- Decision: AC-2 asserts the formula and a planted ranking pair. Rationale: research asked for the components, not
  only the order.
