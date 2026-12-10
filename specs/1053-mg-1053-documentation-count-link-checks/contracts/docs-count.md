# Contract: mg_repo_check docs-count (MG-1053)

```
mg_repo_check docs-count [--root DIR] [--files LIST] [--max N] [--rules TSV] [--commits FILE]
                         [--require-no-specs] [--citations TSV] [--reads TSV --product-reader NAME ...]
                         [--out DIR] [--self-test]
```

Output lines (stdout, sorted within each group):
- `COUNTED <path>`; `EXEMPT <path> (<kind>: <reason>; rule <pattern>)`; `UNKNOWN <path> (prose without a document extension)`
- `EXTERNAL <file>:<line> <target> (not checked)`
- `DEFECT <file>:<line> <text>` for: count over limit (`docs-count: <n> documents exceed max <m>`), unknown file,
  broken link, bad/unknown commit, active spec present, bad citation, product read, product reader not traced.
- Summary `docs-count: <n> of max <m>` (always) and `docs-count self-test: OK` for the self-test.

Exit: 0 no defects; 1 defects; 2 input error (unreadable rules/citations/reads/commits, bad rule, reads without
product reader, bad `--max`).
