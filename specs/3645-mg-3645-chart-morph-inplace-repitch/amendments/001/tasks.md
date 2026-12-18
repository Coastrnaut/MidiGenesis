# Tasks: MG-3645 amendment 001 · catalogue migration rows and a fixed-baseline metadata check

**Input**: spec.md, plan.md, research.md, data-model.md and contracts/metadata-check.md in this folder.

## Phase 1: Setup

- [ ] T001 Add tests/catalog/metadata-baseline.json, a byte-for-byte copy of `git show 3dfe8f526:tests/catalog/metadata.json` (292 entries).

## Phase 2: User Story 1 - Every past change has its row (P1)

**Independent test**: metadata-check passes with the rows, and fails, naming the id, when one row is removed.

- [ ] T002 [US1] Write the 31 rows into tests/catalog/metadata-migrations.json:
  - 29 rows `{id, kind: "class", from, to, commit: "8ed8996b1", reason}`: 18 other→profile, 10 selector→profile and 1 action→profile, taken from the class difference between the baseline and the committed snapshot.
  - `{id: "rg_hemiola", param: "variant", kind: "unit", commit: "c4667ddb0", reason}`.
  - `{id: "rg_hemiola", param: "variant", kind: "integer", commit: "c4667ddb0", reason}`.
  - "reason: Not empty".

## Phase 3: User Story 2 - Regeneration cannot hide a breaking change (P1)

**Independent test**: the selftest's planted cases, plus one manual row removal.

- [ ] T003 [US2] In tests/tools/catalog_metadata_tool.cpp, metadataCheck:
  - Load tests/catalog/metadata-baseline.json. If it is missing or does not parse, fail.
  - Run `compareCatalogMetadata(baseline, committed, migrations)` and print `metadata: breaking against the baseline <kind> <id>[.<param>]: <detail>` for each change.
  - For each class row, compare `from` with the baseline class and `to` with the committed class. On a mismatch, print `metadata: class row mismatch <id>: ...`.
  - Count all of these as problems.
- [ ] T004 [US2] In tests/tools/catalog_metadata_tool.cpp, metadataWrite: compare the baseline with the live catalogue, using the migrations. If any change has no row, print each one and `metadata-write: nothing written`, and exit 1 without writing.
- [ ] T005 [US2] In tests/tools/catalog_metadata_tool.cpp, metadataSelftest: plant three cases:
  - a regenerated class change with no row: detected;
  - the same change with a class row: passes;
  - a class row whose `from` is wrong: detected.

  Factor the baseline checks into one function shared by the check and the selftest.

## Phase 4: User Story 3 - Re-tally (P2)

- [ ] T006 [US3] The re-tally note is in spec.md (§Re-tally note). Confirm its counts with the census report output, and record that in quickstart.md.

## Phase 5: Polish

- [ ] T007 Build Release through the build token, then run metadata-check, metadata-selftest and the manual removal check (on a scratch copy). Run ctest `^catalog\.f(04|05|10)`. Record the pass lines in quickstart.md.

## Dependencies

T001, then T002, then T003, then T004 and T005, then T006 and T007.
