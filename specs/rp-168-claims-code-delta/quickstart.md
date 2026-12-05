# Quickstart: validate RP-168

1. `git cat-file -t 1e7fa69446d241f07b2dabace0690ef746113fcc` prints `commit`.
2. Spot-check rows: `MSYS_NO_PATHCONV=1 git show 1e7fa694:<path> | sed -n '<line>p'` shows the cited code.
3. Structure check (expected: 17 Part 1 rows, every finding has 5 fields, 7 areas): an inline `python -I -c` count
   over the report (see tasks.md T006); no script file is added.
4. `git status --short` shows changes only under `docs/lab/eng-support/claims-code-delta.md` and `specs/rp-168-claims-code-delta/`.
5. Research gate: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` is run by the lead at merge (no native build here).
