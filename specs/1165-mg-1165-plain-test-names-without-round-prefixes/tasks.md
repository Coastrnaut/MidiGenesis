# Tasks: Plain test names without round prefixes (MG-1165)

**Input**: specs/1165-mg-1165-plain-test-names-without-round-prefixes/ (spec.md, plan.md, research.md R1-R5, data-model.md, contracts/, quickstart.md)

**Tests**: requested (FR-005, FR-010): `governance.test_names_plain` and its negative companion; manifest resolution; protected-set hashes.

**Start condition**: only after MG-1033, MG-1087, MG-1163 and MG-1164 are merged (FR-009). Builds and tests only through the build token and test pool, `-j 8` below-normal, own PIDs only. Never edit frozen records, the 23 registration paths, gated spec folders, paper pin files or research docs (FR-007, FR-008).

## Phase 1: Setup

- [ ] T001 Write the baseline into specs/1165-mg-1165-plain-test-names-without-round-prefixes/evidence/: sorted registered names and labels from `ctest --show-only=json-v1` of the configured Release tree (`names-before.txt`, `labels-before.txt`) and `protected-set.tsv` (path, sha256 before) (FR-004, FR-007)
- [ ] T002 [P] Create tests/governance/test_names/planted/ with: a round-token name `governance.r9_example`, a round-token label, a map with a duplicate old row, a map with an unregistered new name, and a name `governance.background_check` that passes (FR-010)

## Phase 2: Foundational

- [ ] T003 Build tests/test-rename-map.tsv (header `kind old new feature`, kind `test` or `label`, new a name or `retired`, sorted by old) from the baseline and the MG-1163 audit capabilities: keep the area prefix, replace the round segment with the capability words, resolve collisions with a qualifier word from the audit row (FR-002, FR-011, FR-012, FR-014)

## Phase 3: User Story 1 - Test names say what they check (P1)

**Independent test**: no registered name or label has a round token; count equal.

- [ ] T004 [US1] Rename every registration and label in tests/**/CMakeLists.txt and tests/**/*.cmake per the map (FR-001, FR-014); a registration inside a protected file is not edited and is reported to the lead (Edge Cases)
- [ ] T005 [US1] Update the live readers in the same change: .github/workflows/*.yml, .github/macos/known-test-failures-core.txt, gate list and waiver files, CMakePresets.json filters, maintained docs (FR-015)
- [ ] T006 [US1] Implement `mg_ledger test-names --build-dir DIR [--map FILE]` in tools/ledger/: segment token rule from FR-001 (split at `.` and `_`; `round`, `round`+digits, `r`+digits), duplicate old, unregistered new, collision; exit 0/1/2; plain string steps (FR-005)
- [ ] T007 [US1] Register `governance.test_names_plain` and `governance.test_names_plain_negative` in tests/governance/test_names/test_names.cmake; write `names-after.txt` and `labels-after.txt`; counts equal (FR-004, SC-001, SC-005)

## Phase 4: User Story 2 - Old names still resolve (P1)

**Independent test**: every manifest-cited and ledger-cited name resolves; unresolved = 0.

- [ ] T008 [US2] Teach `mg_ledger` record, premerge and evidence in tools/ledger/ to resolve a non-registered name through the map; evidence shows `current (recorded: old)` or `retired by MG-NNNN` (FR-006, FR-013)
- [ ] T009 [US2] Resolve every name cited by tracked manifests, `.autonomy/evidence` manifests and ledger records; write evidence/manifest-resolution.tsv with unresolved = 0 (FR-006, SC-003)

## Phase 5: User Story 3 - Frozen and registered files untouched (P1)

**Independent test**: protected-set hashes equal.

- [ ] T010 [US3] Recompute protected-set.tsv after the change; every sha256 equal; regenerate `mg_ledger evidence` and `owner-review --write` (FR-007, SC-004)

## Phase 6: Polish

- [ ] T011 Hand the map path to research for RP-235 (research docs reworded there, not here) and note it in evidence/README.md (FR-008)
- [ ] T012 Targeted tests through the test pool: `governance.test_names_plain`, the governance-docs group, the ledger tests, and every renamed area's tests

## Dependencies

T001 (baseline) -> T003 -> US1 (T004-T007) -> US2 (T008-T009) -> US3 (T010) -> Polish. T002 any time before T007.

## Parallel examples

- T002 beside T003; T005 beside T006 (disjoint files).

## Implementation strategy

One rename change (T004-T005) with the map and check, then the ledger lookup so recorded features still resolve, then the protected-set proof.
