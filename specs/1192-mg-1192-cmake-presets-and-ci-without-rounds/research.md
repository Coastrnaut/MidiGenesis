# Research: MG-1192

## R1. Comment rewording (kind 1)
- **Decision**: drop round words and round-plan ids (`R6-265`, `R8F27-AC02`); keep MG ids and chore/fix ids (`C48-1`,
  `F1`); add an MG id only when the ledger records one for that change (`mg_ledger` lookup), never invent one.
  Example: "MG-841 (R6-265): gate runner" -> "MG-841: gate runner".

## R2. Test names and sub-commands (kinds 2, 3)
- **Decision**: apply MG-1165's map rows only. For every ctest regex, serial list and known-failure list in the four
  areas, `ctest -N -R <regex>` (or the list's names) before and after must give the same selected set under the map.
  Sub-command renames keep the old sub-command as an alias in the owning test driver. If MG-1165 has not landed, these
  lines are left and stay on the ratchet (spec Assumptions).

## R3. Integration review schema (kind 4 exception)
- **Finding**: `mg.r8.integration/1` is read only by cmake/integration_review.cmake:62 and written only by the tests in
  tests/governance/r8/integration_common.cmake:85 and integration_allowed_paths.cmake:61; no tracked review file holds it.
- **Decision**: the reader accepts `mg.integration/2` and `mg.r8.integration/1` (same fields); test writers use the new
  string; one test case writes the old string and must pass. The old string lives in one line of
  `cmake/integration_review_legacy_schema.txt`, read by the reader and by that test, and kept by an allow-list `file`
  row (reason `kept-name`); an allow-list `name` row cannot hold it because MG-1184 requires a name row to be a path
  part.

## R4. Other meanings (kind 5)
- **Decision**: add `round_trip`, `[math]::round(` and `round like` to `docs/lab/history-words/engineering-other-meanings.txt`
  if absent; "fix round F1" is reworded under R1 (it is round wording, not another meaning).

## R5. Kept paths (kind 4)
- **Decision**: paths under docs/lab/engineering/rounds/ and tests/repo_check/drivers/r6-*.cmake stay; MG-1195 and the
  test-folder features repoint them.
