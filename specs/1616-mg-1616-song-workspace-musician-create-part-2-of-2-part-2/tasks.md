# Tasks: Portable archives past 4 GiB (MG-1616, AC-2 first slice)

**Input**: plan.md, spec.md, data-model.md, contracts/container-zip64.md, quickstart.md

## Phase 1: Setup

- [x] T001 Add `ContainerWriteOptions{maxBytes, zip64Threshold}` and the `writeContainer(target, entries, options)` overload; update the format comment (ZIP64 now allowed) in include/midigenesis/workspace/archive_container.h

## Phase 2: Foundational

- [x] T002 Writer in src/workspace/archive_container.cpp: an entry is in the large form when its size or position is >= the threshold ("local header sizes 0xFFFFFFFF + extra 0x0001 {uncompressed u64, compressed u64}; central sizes and offset 0xFFFFFFFF + extra 0x0001 {uncompressed, compressed, offset}; version needed 45"); the archive end gets the ZIP64 end record and locator when any entry is large or the directory position or size is >= the threshold; keep the 4 GiB refusal as the default cap `maxBytes`; bytes unchanged otherwise
- [x] T003 Reader in src/workspace/archive_container.cpp: locator right before the classic end, end record right before the locator, "directory offset + size equals the end-record offset"; resolve 0xFFFFFFFF fields from extra 0x0001 ("a 0xFFFFFFFF field without its extra value is refused"); local sizes from the local extra; `localMatchesCentral` on resolved sizes; refusals are `ws.archive.format`; `ContainerLimits::maxArchiveBytes` default unchanged

## Phase 3: User Story 1 - large archive round trip (P1)

**Goal**: FR-001..FR-007. **Independent test**: `core.archive_container_zip64`.

- [x] T004 [P] [US1] Write tests/core_standalone/archive_zip64_check.cpp mode `planted`: threshold 64 on small entries -> round trip (sizes, offsets, CRC, extracted bytes), ZIP64 signatures present; default threshold -> bytes equal to the plain overload and no ZIP64 signature; threshold at an exact entry size -> large form; damaged locator pointer, damaged end-record signature, removed extra field, local/central size disagreement -> `ws.archive.format`
- [x] T005 [P] [US1] Same file, mode `large`: skip ("skipped") under 8 GiB free; else a 2.1 GiB source written twice into a 4.2 GiB archive, read back with a raised limit, both entries' CRC recomputed from the archive bytes, temporary files removed
- [x] T006 [US1] Register `core.archive_container_zip64` and `core.archive_container_zip64_large` in tests/workspace_saving.cmake; add `core.archive_container_zip64_large` to MG_GATE_FULL_TESTS in tests/gate_scope.cmake

## Phase 4: Polish

- [x] T007 Build mg_core_tests; run `^core\.(archive_container_zip64|workspace_archive_standalone)$` plus the archive Qt tests (`test_workspace_archive`, `test_workspace_archive_import`) and candidate_export
- [x] T008 Run `^governance\.(interface_index|r6_test_honesty|gate_core_step_dropped_list)$`; add honesty or dropped-list rows if reported

## Dependencies

T001 -> T002 -> T003 -> T006 -> T007 -> T008; T004/T005 in parallel with T002/T003.

## Implementation strategy

MVP = US1 (the only story). Compression, encryption, compact history and the import-limit raise are the proposed split.

## Phase 5: Convergence

- [x] T009 Put a small entry past 4 GiB in the large check and read it back (the second 2.1 GiB entry starts below 4 GiB) per SC-001 (partial)
