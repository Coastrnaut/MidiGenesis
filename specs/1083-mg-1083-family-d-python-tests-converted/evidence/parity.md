# Parity evidence (Codex steering rule, relayed by the lead 2026-12-12)

MG-1083 itself (the family D map, slices and audit rows) removes or replaces no wrapper or Python script; this branch
deletes no file (`git diff --diff-filter=D main...HEAD` is empty). Every Family D removal was made by its slice
feature after its own proof, recorded with that slice: MG-1083b (7771bdd08), MG-1083c1 (bd447a48b), MG-1083c2
(ead5b32c3), MG-1083c3 (165ed8493: old = new 53/51/76, oracle mutants 0 disagreements), MG-1083c5 (5bb73b3c8: side by
side 56/56, 32/32), MG-1083d (e7f8e7061). Any later removal under this map records output bytes, exit codes and the
planted-failure refusal and exit in that slice's evidence/ before the file goes; no second batch is made for files a
slice already covers.
