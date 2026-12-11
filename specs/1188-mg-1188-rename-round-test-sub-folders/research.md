# Research: MG-1188

## R1. Folder names (no collision with any tracked path, checked 2026-12-10)

| Old prefix | New prefix | Why |
|---|---|---|
| tests/governance/r6/ | tests/governance/ (its one child `gate_workflow/` moves up) | 1 file, gate workflow check |
| tests/governance/r7/ | tests/governance/portability/ | Linux/macOS and Python-to-C++ checks (equivalence, thin wrappers, portable repo_check, windows-only labels) |
| tests/governance/r8/ | tests/governance/repo_structure/ | test census, families, paths, select, dep graph, baselines, test moves |
| tests/ledger_cpp/r8/ | tests/ledger_cpp/planning/ | backlog, stale, later-id, status accounting |
| tests/journeys/r6/ | tests/journeys/ | the only folder under tests/journeys |

Alternatives: MG-1033 capability folders (not landed; a second move later adds its own map rows).

## R2. Pins

- **Finding**: no tracked `*frozen.json`, hash list or the registration list (`tools/ledger/repath.cpp`) names a path
  under the five folders. Re-checked with `mg_ledger registration-paths` and a fixed-string search at implement time.

## R3. Readers

- Live readers are listed at implement time with
  `git grep -l -F -e tests/governance/r6/ -e tests/governance/r7/ -e tests/governance/r8/ -e tests/ledger_cpp/r8/ -e tests/journeys/r6/ -- . ':!specs' ':!.autonomy' ':!docs/lab'`
  plus relative includes inside the moved folders (`${CMAKE_CURRENT_LIST_DIR}`-relative includes keep working).
  docs/lab/engineering living docs are repointed; dated records under docs/lab are not (path map resolves them).
- Files created later in `tests/governance/r8/` by MG-1184/1185 (round_wording fixtures) move with the folder and get
  map rows like the rest.

## R4. Path map name

- **Decision**: `docs/lab/history-words/engineering-path-map.tsv`, the shared file of MG-1186 (engineering files in
  the shared folder are named `engineering-*`), replacing the spec's `path-map.tsv`.
