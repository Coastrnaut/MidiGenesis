# Contract: comment-only change

1. A file in `evidence/pins.tsv` keeps its bytes.
2. A changed Python file parses to the same code once docstrings are removed.
3. Every captured output keeps its sha256.
4. Every remaining round word in `scripts/` is a row of `evidence/kept-lines.tsv`.
5. No holdout path is read, listed or run.
