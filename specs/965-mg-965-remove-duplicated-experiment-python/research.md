# Research: MG-965

## R1 Order of deletion
- Decision: per module, only when its port is merged and its equivalence row passes; unproven sections become named
  exemptions instead of blocking the rest.
- Rationale: owner removal rule; partial progress stays safe.

## R2 Thin calls
- Decision: keep module names research scripts and tests import (freeze constants, corpus `load`, validity command
  names) as thin calls.
- Rationale: plan text "thin calls remain where research scripts name the module"; E48 `load_stored` is pinned.

## R3 stats.py
- Decision: unchanged; removed from the run path only (no import outside the parity test and its oracle use).
- Rationale: owner Q1 option A; deleting it is a later owner decision.

## R4 Check placement
- Decision: cmake -P script with planted copies, PASS `r7_experiment_scripts: OK`, FAIL `(^|\n)FAIL `.
- Rationale: matches r7 governance checks; needs no build, Python or network.

## R5 Thin-wrapper enforce
- Decision: switch MG-961's default MODE to enforce in the same commit as the deletions; the planted logic-site copy
  must fail.

## R6 E26 subprocess
- Decision: e26/analysis.py imports subprocess today (clean-room rerun); unless its wave removed it, it is an exemption
  row with its reason.
