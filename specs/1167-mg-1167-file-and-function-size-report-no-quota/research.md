# Research: MG-1167

## R1. Determinism vs date
- Finding: the spec's report entity names a date; a date breaks FR-009.
- **Decision**: the body holds no date or time; the commit sha is passed with `--commit SHA` (default `unknown`), so
  two runs on the same tree and option give the same bytes.

## R2. C++ function scanner
- **Decision**: walk characters, skipping `//` and `/* */` comments, string and character literals (including raw
  strings `R"(...)"`); at depth 0 (or inside a namespace or class body), a `{` that follows a `)` (optionally with
  `const`, `noexcept`, `override`, `-> type` between) opens a function; its name is the identifier before the matching
  `(`. Length runs from the line of that name to the closing `}` line inclusive. Lambdas and macro bodies count in the
  enclosing function. Known limits are printed in the report.

## R3. CMake functions
- `function(name ...)` to `endfunction()`, `macro(name ...)` to `endmacro()`; same length rule.

## R4. Areas and exclusions
- Product: src/, include/; tooling: tools/; tests: tests/; build: cmake/ and every CMakeLists.txt. Excluded:
  MG-1006's generated and third-party rules plus `fixtures/` and `planted/` folders, each listed with its rule.
- Pinned: the 23 registration paths (`mg_ledger registration-paths`) and files named in any `*frozen.json`.

## R5. Change section
- **Decision**: parse the committed copy's two tables and totals (plain line steps); compare by path (files) and by
  path plus name (functions); a file present in both under different paths with equal content hash is reported as
  moved only when the old copy carries hashes; otherwise it appears as left and entered.
