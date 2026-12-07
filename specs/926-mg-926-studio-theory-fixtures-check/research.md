# Research: MG-926

- Decision: verdicts in the outcome with exit 0 (`pass` | `fail`). Rationale: src/cli/studio_core.h: "verdicts of
  checks that ran are reported in result.outcome with exit 0". Alternative: a non-zero exit for a failed check
  (rejected: breaks the studio table).
- Decision: write-manifest refusal is `studio.validation.fixtures` (exit 5, studio.validation.* family).
- Decision: write-manifest carries `generator` and `test.regenerate` from the existing manifest. Rationale: the
  committed manifest's generator sha256 (5d4de926...) names an older validity.py; validity.py itself would no longer
  reproduce it, so carrying the informational block is the only route to byte identity.
- Decision: the Pearson procedure of definitions section 12 is ported inside the module (it is the frozen definition,
  not the product key estimator), used only to recompute the printed worked-example values.
- Decision: the self-test messages quote `got` as a Python list repr so the text equals validity.py's.
