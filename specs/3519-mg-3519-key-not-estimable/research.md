# Research: MG-3519

- **Decision**: fix the reports, not the estimator. **Rationale**: `estimateKey` keeps C major for undefined input by the
  MG-736 contract (`legacyKey` "today's estimateKey result, bit-identical"); chart analysis, the fit commands and frozen
  experiment results read it. Changing it would move recorded numbers. **Alternative**: return an optional from
  `estimateKey` (rejected: wide change, moves frozen outputs).
- **Decision**: decide "undefined" from `estimateKeyWith(...).defined`. **Rationale**: the same rule (D7) the theory key
  command, the findings key check and the section check already use, so every surface agrees.
- **Decision**: keep JSON shapes; strings change to the wording, numbers to null. **Rationale**: readers (review scripts,
  goldens) keep parsing; only the undefined case differs.
- **Guard evidence**: scripts/experiments/review/accept.py reads kit key maps only; src/cli/suggest.cpp reads no key
  estimate; chart scores take `chartTerms`, which reports unknown below 3 pitch classes and is not touched.
