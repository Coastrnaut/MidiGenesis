# Research: `studio stats association` (MG-901)

## D1. Bootstrap over arbitrary units by index

- Decision: an index form of `_boot_values` (`bootIndexed`): for each resample, `drawIndices(n)` (percentile) or
  `drawClusterUnits(sizes)` (two-stage cluster), the statistic called on the drawn index list, NaN statistics counted
  as undefined. Spearman/Kendall rows draw (x, y) pairs, known groups draw (group, value) units, ICC draws whole
  clusters (one-level `_draw` over groups), effective_number_ci draws songs as one-unit clusters (a one-item cluster
  takes no random number, as `_draw`).
- Rationale: the MG-899 engine resamples doubles; these statistics read pairs, labels or groups. Drawing indices with
  the same routines keeps the RandomStream sequence identical (draw order criterion).

## D2. Numbers and types

- Decision: x and y entries must be finite JSON numbers (bool refused; integers converted exactly, |x| < 2^53); the
  `_finite`-based methods (icc, auc, cliff, cluster_mean_t, known_groups) accept any list and drop non-numbers as
  stats.py does. Kendall counts in 64-bit integers; `(conc - disc) / den` converts both exactly.
- Spearman: `_ranks` is a stable sort by value; mid-rank `(i + j) / 2 + 1`; means with CPython sum; the squares with
  `pymath::pow(x, 2)` as CPython float_pow.

## D3. Matrix keys and order

- Decision: song and metric names are strings ordered by byte (equal to Python code-point order for UTF-8); the
  bootstrap of effective_number_ci rebuilds the `f"{k}:{song}"` keys and sorts them as text, so pairwise spearman sees
  the same order (and so the same sums) as stats.py.
- Table values: numbers or null; booleans count as 0/1 as Python `float(True)`; other types exit 2.

## D4. Jacobi and linkage

- Decision: `jacobi_eigenvalues` statement by statement (sum of squares in row-major order, off-diagonal norm,
  rotations, stable descending sort); `average_linkage` keys compared as Python tuples (float, then strings, lists
  lexicographically); `clusters_at` returns sorted unique member lists.

## D5. Kappa categories

- Decision: ratings all strings or all integers; categories are the distinct values ordered by `str(x)` (decimal
  text for integers), sums in that order.

## D6. Parity comparison

- Decision: as MG-899/MG-900: the governance test assembles the expected result from stats.py for every reference case
  of the six methods and synthetic cases and compares field by field (exact floats, int vs float type, NaN/inf null),
  with a planted perturbation.
