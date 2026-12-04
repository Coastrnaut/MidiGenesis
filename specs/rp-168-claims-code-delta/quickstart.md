# Quickstart: validate RP-168

1. `git cat-file -t fc24fa1b3ec5e9866cad51fb10817fb62dc1747c` prints `commit`.
2. Spot-check rows: `MSYS_NO_PATHCONV=1 git show fc24fa1b:<path> | sed -n '<line>p'` shows the cited code.
3. Structure check (expected: 17 Part 1 rows, every finding has 5 fields, 7 areas): an inline `python -I -c` count
   over the report (see tasks.md T006); no script file is added.
4. `git status --short` shows changes only under `docs/lab/eng-support/claims-code-delta.md` and `specs/rp-168-claims-code-delta/`.
5. Research gate: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` is run by the lead at merge (no native build here).
