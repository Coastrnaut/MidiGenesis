# Handoff to engineering: RP-208 (for MG-1129, after T6)

Research needs these facts from MG-1129 to fill §5 of `docs/lab/research-review-audit/rp208-method10-table3-check.md`.
Research runs no build, binary or test; it reads committed files only.

- E1. The MG-1129 commit and the path of its committed golden file (one row per Table III row and method, or the rows it covers).
- E2. The path and commit of the passing CTest log that checks those goldens.
- E3. The z value used (1.959964 or 1.96) and the number of decimals in the goldens.
- E4. Please include all 18 Table III rows for method 10, with at least the ten rows where methods 8 and 10 differ
  (§4 of the record). Do not use the method-10 lower limit of (1, 97, 1, 1) as a printed golden (print slip, b11);
  use 0.873672.
- E5. MG-1129 must not change the method-8 function, its method id or the frozen RC1 captures (steer §8).

Findings from the comparison (FAIL or missing rows) will be added below as F1, F2, ... once §5 is filled.
