# Research: MG-1165

## R1. Round token rule
- **Decision**: split a name or label into segments on `.` and `_`; a segment is a round token when it is `round`,
  `roundN`, or `r` followed only by digits (r5, r12), matched by plain character steps (MG-1184's rule and
  `research-terms.txt`). Segments such as `background` never split to a token.

## R2. Where names are registered
- **Decision**: names come from `add_test(NAME ...)` calls and helper functions (for example `_mg_r6_277_jobs_test`,
  `mg_add_*`); the baseline is taken from the configured tree (`ctest --show-only=json-v1`), not from source text, so
  helper-built names are included.

## R3. Who else names tests
- Live readers to update in the same change: CI workflows (known-failures lists, shard lists), `.github/macos/known-test-failures-core.txt`,
  gate waiver and list files, CMakePresets.json filters (label names after MG-1164), maintained docs.
- Not updated (resolve through the map): ledger records, gate manifests, `known-flaky.txt` of past runs, specs/,
  research docs.

## R4. Ledger lookup
- **Decision**: `mg_ledger` loads the map once; when a recorded name is not registered, it looks it up as `old` and uses
  `new`; evidence prints `current (recorded: old)`. `retired` rows print `retired by MG-NNNN`.

## R5. Helper-function names with round tokens
- Function names such as `_mg_r6_277_jobs_test` are CMake identifiers, not test names: renamed here only when the
  function is local to the renamed registrations; otherwise left to MG-1185's file wording ratchet.
