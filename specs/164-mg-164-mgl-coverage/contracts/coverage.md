# Contract: MGL coverage (MG-164)

## Core (Qt-free, include/midigenesis/mgl/coverage.h)

| API | Contract |
|---|---|
| `const std::vector<ConstructInfo>& constructCatalog()` | Unique ids and JSON identities; non-empty semantics; ≥ 100 counted (compiled or validated). |
| `const ConstructInfo* findConstruct(id)` | nullptr when unknown. |
| `std::size_t countedConstructs()` | Number of entries with realization ≠ recorded. |
| `std::string coverageMatrix()` | Markdown table + totals per realization; deterministic. |

## Language changes (no syntax change)

- `TRACK X { THEME <phrase> }` on an engine-less track tiles the resolved phrase (origin `phrase:<name>`); unknown names still
  `mgl.sem.unknown_reference`.
- `DENSITY d` (track) and `IN S { DENSITY d }` keep `floor((i+1)d) > floor(id)` of each engine cell's notes; theme/phrase tiling,
  patches, locked and retained notes unaffected; no `mgl.compile.unrealized` note for DENSITY any more.

## CLI

`midigenesis mgl coverage [--out FILE]` → the matrix; exit 0, 2 (usage), 3 (write).
