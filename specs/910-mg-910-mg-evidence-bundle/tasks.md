# Tasks: `mg_evidence bundle write/verify/compare` and `lineage write/query/check` (MG-910)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/bundle-lineage-cli.md, quickstart.md
**Tests**: requested (FR-011): `evidence.r7_bundle`, `evidence.r7_lineage`
**Gate**: G1 merged into this branch; the `pretty-unicode` writer form of MG-912 T004 present (or added here first).

## Phase 1: Setup

- [ ] T001 Add zipstore.cpp, bundle.cpp, bundle_commands.cpp, lineage.cpp and lineage_commands.cpp to tools/evidence/CMakeLists.txt; declare bundleCommands() and lineageCommands() in tools/evidence/commands.h and append them in tools/evidence/commands.cpp
- [ ] T002 [P] Add docs/cli/schema/evidence-bundle-write.schema.json, evidence-bundle-verify.schema.json, evidence-bundle-compare.schema.json, evidence-lineage-write.schema.json, evidence-lineage-check.schema.json and evidence-lineage-query.schema.json (data-model.md)
- [ ] T003 [P] Write tests/evidence/bundle/oracle.py and tests/evidence/lineage/oracle.py (python -I; patch platform.node to COMPUTERNAME/HOSTNAME and platform.python_version to None; call bundle, verify, compare_bundles plus the cleanroom_main compare-mode writer, lineage_write, lineage_check, lineage_query; print canonical JSON or `error <exit> <message>`) (research D7)
- [ ] T003a Allowlist tests/evidence/bundle/oracle.py and tests/evidence/lineage/oracle.py in tools/repo_check/checks/no_python_tooling.cpp as Temporary entries with successor MG-962 (the Python removal), as G1 did for tests/evidence/registry/oracle.py
- [ ] T003b Register any planted sha256-like literal of the new test scripts as `input` in tests/fixtures/pins-manifest.json when the governance pin check reports it

## Phase 2: Foundational

- [ ] T004 Implement CRC-32, the stored-zip writer with Python's zipfile bytes (version 20, flag 0x0800 for non-ASCII names, DOS date 0x0021 time 0, made-by 0x0314, external attributes 0x81A40000, no extra fields, no data descriptor; zip64 refused with exit 3 `evidence.io.zip64`) and the stored-zip reader (central directory order, local header data; any other method or a bad signature is "not a zip") in tools/evidence/zipstore.h/.cpp (research D1, D2)
- [ ] T005 Implement the code-point volatile scanner (ISO and ABS patterns with Python's Unicode `\s`, `\d`, `\w`; leading `/` plus letter) and strip_volatile with 12-significant-digit floats in tools/evidence/bundle.cpp (FR-002, research D3, D5)

## Phase 3: User Story 1 - bundle write and verify (P1)

- [ ] T006 [US1] Implement canonical(rel, raw) (binary suffixes `.mid .midi .zip .wav .png .gz`, non-UTF-8 raw, `.json`, `.jsonl`, text with `<utc>`/`<path>`), bundleRows, partRoot and bundleWrite (excluded names `bundle.zip`, `bundle-manifest.json`, `*.tmp`; environment files `run.log`, `journal.jsonl`, `resume.json`, `selfcheck-probe.json`; environment.json with host, python null, raw_kept, whole; atomic writes) in tools/evidence/bundle.h/.cpp (FR-001, FR-002, FR-004, FR-012)
- [ ] T007 [US1] Implement bundleVerify (unlisted, missing, size, sha256, root reasons in Python's order; no manifest 5) in tools/evidence/bundle.cpp (FR-003)
- [ ] T008 [US1] Register `bundle write RUN [--out FILE]` and `bundle verify BUNDLE` in tools/evidence/bundle_commands.cpp (contract)
- [ ] T009 [US1] Write tests/evidence/bundle/bundle.cmake part 1: plant a run folder (JSON with volatile keys, ISO and path strings, floats; JSON lines with blank lines; CRLF text with times and paths; non-UTF-8 bytes; a `.mid`; environment files; a non-ASCII name; a `.tmp` and an old bundle.zip) on two copies, bundle with the oracle and mg_evidence, compare zip and manifest bytes; verify clean and the five damaged copies; the five refusals (SC-001, SC-002)

## Phase 4: User Story 2 - bundle compare (P1)

- [ ] T010 [US2] Implement fieldDiff, envFields, firstOffset, compareBundles and the compare-mode report (JSON pretty-unicode and Markdown as cleanroom_md) in tools/evidence/bundle.cpp; register `bundle compare --reference A --candidate B [--report-dir DIR] [--root DIR]` (FR-005)
- [ ] T011 [US2] Extend tests/evidence/bundle/bundle.cmake with the five planted pairs (identical, one content byte, volatile-only, extra content file, damaged side), comparing report JSON and Markdown bytes; register `evidence.r7_bundle` (SC-002)

## Phase 5: User Story 3 - lineage (P2)

- [ ] T012 [US3] Implement runFacts, lineageRecord, recordName, tableItems (refusals as Python) and lineageWrite in tools/evidence/lineage.h/.cpp (FR-006)
- [ ] T013 [US3] Implement provStructure, lineageChain, lineageHashes, lineageCheck (0 records = broken; broken sorted by id) and lineageQuery in tools/evidence/lineage.cpp (FR-007, FR-008)
- [ ] T014 [US3] Register `lineage write|query|check` with their default folders in tools/evidence/lineage_commands.cpp (contract)
- [ ] T015 [US3] Write tests/evidence/lineage/lineage.cmake: plant a run folder with two entry folders (result, manifest with configurations and clis, attempts.jsonl), bundle it, plant a table list with tables and numbers; write records on both sides and compare bytes; check ok; query; the seven planted breaks and the malformed table lists (SC-003); register `evidence.r7_lineage`

## Phase 6: Polish

- [ ] T016 Run `ctest -R "^(evidence\.r7_bundle|evidence\.r7_lineage)$"` and the full Release suite through the build token (SC-004); confirm no input under out/r6-holdout or registered inputs is used, multiplicity_registry.json and frozen texts are byte-unchanged, and no process is started by these commands (SC-005, FR-010)

## Dependencies

- Gate -> T001..T005 -> US1 (T006..T009) -> US2 (T010, T011) -> US3 (T012..T015) -> T016.
- US3 uses bundle write to build its planted bundle; US2 uses bundle write for its pairs.

## Parallel examples

- T002 and T003 after T001; T004 and T005 touch separate files.

## Implementation strategy

MVP: US1 (bundle write and verify), then compare, then lineage.
