# Contract: check-package test-only library rule (MG-2096)

`mg_repo_check check-package <package root> [existing options]`

- New problem: `test-only library shipped: <path>` for each file whose lower-case name starts with one of the prefixes
  of research.md and ends with `.dll`, or starts with `libqt6test.so` / `libqt5test.so`.
- Exit 1 when any problem is found (unchanged rule); exit 0 for a complete package without such a file.
- `--self-test` runs the planted cases of data-model.md with the existing ones.
