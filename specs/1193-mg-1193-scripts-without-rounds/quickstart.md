# Quickstart: check MG-1193

1. `evidence/pins.tsv`: every pinned file has the same blob hash before and after (`git diff --stat` shows none of them).
2. `evidence/parsed-code.tsv`: every row `yes`.
3. `evidence/outputs-before.tsv` equals `evidence/outputs-after.tsv`.
4. `ctest -N` test names identical; targeted tests (R3 list and `^(governance|docs)\.`) pass through the test token.
5. `mg_repo_check round-wording --summary`: `scripts/` live lines equal kept-lines rows not marked `other-meaning`;
   `mg_ledger registration-unchanged --base <before>` passes.
