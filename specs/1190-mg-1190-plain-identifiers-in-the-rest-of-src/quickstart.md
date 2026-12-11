# Quickstart: check MG-1190

1. Build Release through the build token (agent-ninja-release); no new warning.
2. `evidence/ctest-before.txt` = `evidence/ctest-after.txt`; `evidence/commands-before.txt` = `evidence/commands-after.txt`.
3. Targeted tests through the test token: `cli.`, `mcp.`, the studio and GUI tests (with `QT_QPA_PLATFORM=offscreen`
   and a timeout) and `^(governance|docs)\.`; all pass, the catalog check included.
4. `mg_repo_check round-wording --summary`: the area's live lines equal the rows of `evidence/kept-lines.tsv` not
   marked `other-meaning`; `governance.no_round_wording` passes.
5. `git diff --stat` shows edits only in the area, the catalog page and the two history-words files.
