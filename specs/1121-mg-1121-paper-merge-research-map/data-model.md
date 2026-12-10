# Data model: MG-1121

- **outline-census.tsv**: line 1 `# base <40 hex>`; then sorted rows `C<nn>\tC<nn>-R<n>\tE<n>\t<citekey>\t<locator>`; 20 distinct claims, 80 distinct reasons, one row per E-line (392 at this branch's base). Unique key: (claim, reason, E).
- **final-set.txt**: line 1 `# base <40 hex> map e34ec8af3`; section `paths` (19 lines); section `records` (8 lines `path\tsha256`); section `append-only` (1 line `docs/lab/paper/deviations.md\tsha256\tbytes`).
- **Locator row** (MG-1123): path, last commit, blob id, sha256, new home.
