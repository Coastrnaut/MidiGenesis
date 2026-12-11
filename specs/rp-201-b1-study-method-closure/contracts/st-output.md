# Contract: ST output and closure table

1. `st_dstar_exact_output.txt`: a header (model, s, C, method, input file sha256), 120 row lines in data-model order,
   then a summary block with the labels: `rows`, `lemma holds`, `G1 rows (exact)`, `G1 max |d*-d|`,
   `G1 class mismatches`, `within 0.005`, `over 0.005`, `max z`, `self-check`.
2. `st-dstar-rerun.md`: inputs with commits; method; results per FR-003 (a)-(d); verdict lines:
   `lemma: PASS|FAIL`, `G1 bound 0.046: PASS|FAIL`, `literal 0.005 per scenario: PASS|FAIL (k/120)`;
   independence statement (no b103/b98/b113 code imported or copied); reviewer line "RT review: to be done by a
   non-writer reviewer".
3. `b1-closure.md`: table header
   `| # | Item | Evidence (path, commit) | sha256 | Reviewer role | Reviewer | Status | Missing piece |` with 5 rows and a
   counts line `Closed k of 5`.
