# Quickstart: check MG-1194

1. `evidence/untouched.tsv`: every row equal.
2. `mg_ledger validate` output before and after: identical.
3. Through the test token: `ctest --preset windows-msvc-release -R "^(governance|docs)\.|^mcp\.tool_catalog_current$"`: all pass (`docs.links` included).
4. `mg_repo_check round-wording --summary`: area live lines equal kept-lines rows not marked `other-meaning`.
5. `git diff --stat` touches no file outside the area list and no CLAUDE.md.
