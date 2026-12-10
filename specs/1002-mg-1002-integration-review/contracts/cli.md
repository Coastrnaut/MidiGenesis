# Contract: cmake/integration_review.cmake

```text
cmake -DREPO=<repo> -DBASE=<ref> -DCANDIDATE=<ref> -DREVIEW=<review.json> -P cmake/integration_review.cmake
```

Output: one line per finding through CMake `message(NOTICE ...)` (stderr; CTest captures both streams), in this order:
- `drift: base moved <n> commits since pin <sha12>` | `drift: no pin given` | `REWRITTEN pin <sha12> (not an ancestor of the base)`
- `base preserved` | `base not merged`
- `SEMANTIC <path>` (0..n)
- `OUTSIDE <path>` (0..n), then `allowed paths: OK (<n> files)` or `allowed paths: <k> outside`
- `RESTRICTED <sha12>`, `UNAUTHORIZED <sha12>`, `UNPICKED <sha12>` (0..n), then `cherry-picks: OK (<k> authorized)`
  when there are no blocking cherry-pick findings and a restricted ref is given
- last line: `integration review: OK (<summary>)` or `integration review: BLOCKED (<blocking codes>)`

Exit codes: 0 OK, 1 BLOCKED (`cmake_language(EXIT 1)` after printing), 2 usage error (`integration review: usage: <why>`).
Side effects: none on the reviewed repository (no ref, index, work tree or object change; no fetch, push or delete).

CTest: governance.r8_integration_allowed_paths, governance.r8_integration_ref_drift,
governance.r8_integration_cherry_picks (drivers print `<driver>.cmake: all N cases ok`).
