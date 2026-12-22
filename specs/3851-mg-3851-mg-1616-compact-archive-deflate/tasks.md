# Tasks: Compact portable archive with in-house DEFLATE (MG-3851)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/compact-archive.md, quickstart.md
**Tests**: requested (FR-006).

## Phase 1: Setup

- [X] T001 Declare `Result<std::string> deflateBytes(std::string_view)` and `Result<std::string> inflateBytes(std::string_view, std::uint64_t declaredSize)` with the format notes in include/midigenesis/workspace/deflate.h, and add src/workspace/deflate.cpp to the workspace core sources in src/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Implement inflateBytes (stored, fixed, dynamic blocks; canonical Huffman by counts; refusals "reserved block type", "stored length check", "bad code lengths", "bad symbol", "distance too far back", "stream ends early", "more data than declared", "less data than declared" as ws.archive.deflate) in src/workspace/deflate.cpp
- [X] T003 Implement deflateBytes (32 KiB window, 3-byte hash chains of at most 64 steps, matches 3-258, one final fixed-Huffman block for the whole entry (see research.md, convergence note), empty input as one empty fixed block) in src/workspace/deflate.cpp

## Phase 3: User Story 2 - standard vectors (P1)

- [X] T004 [US2] Write tests/core_standalone/archive_deflate_check.cpp mode `vectors`: a test-side LSB-first bit writer builds a stored block, a fixed block with literals and a back reference, a dynamic block with explicit code lengths, and a mixed three-block stream with an overlapping copy and a cross-block reference; each inflates to its known bytes; writer round trips (empty, one byte, repeats, random, 3 MiB text)

## Phase 4: User Story 3 - corrupt streams (P1)

- [X] T005 [US3] Add mode `planted` to tests/core_standalone/archive_deflate_check.cpp: reserved block type, stored LEN/NLEN mismatch, distance beyond output, over-subscribed code lengths, stream cut short, more data than declared - each refused with ws.archive.deflate
- [X] T006 [US3] Register core.archive_deflate_vectors and core.archive_deflate_planted in tests/workspace_saving.cmake

## Phase 5: User Story 1 - compact archive (P1)

- [X] T007 [US1] Add ContainerWriteOptions.deflate ("compress each entry when the result is smaller, the entry is at most 256 MiB and uncompressed / compressed <= 100; else store it"; method 8, version needed 20 or 45) to include/midigenesis/workspace/archive_container.h and the writer in src/workspace/archive_container.cpp
- [X] T008 [US1] Inflate method-8 entries in extractContainerEntry and readContainerEntry (CRC-32 and size checked; unfinished file removed) in src/workspace/archive_container.cpp
- [X] T009 [US1] Accept method 8 in validateArchiveEntries (ratio limit unchanged; other methods, encryption and data descriptors still refused) in src/workspace/archive_import.cpp
- [X] T010 [US1] Add ArchiveRequest.compact and pass it to the container writer in include/midigenesis/workspace/archive.h and src/workspace/archive.cpp
- [X] T011 [US1] Add `--compact` to `midigenesis_ws export` (archive format only; else usage, exit 2; output says compact) in src/cli_ws/ws_cli.cpp
- [X] T012 [US1] Add a compressed-container case (small entries compressed, read back, a damaged byte refused) to mode `planted` of tests/core_standalone/archive_deflate_check.cpp
- [X] T013 [US1] Write tests/workspace_qt/test_workspace_archive_compact.cpp (200 versions on two branches; compact archive smaller than the snapshot database and than the stored archive; import with identical version ids, history entries and digest, branches, blob digest, workspace id; a damaged compact archive refused with nothing created) and register it in tests/workspace_saving.cmake

## Phase 6: Polish

- [X] T014 Add a ws CLI test for `--compact` in tests/workspace_qt/test_ws_cli.cpp and core-step rows if the gate core filter drops new tests (tests/governance/gate_core_step/core-step-dropped-tests.tsv)
- [X] T015 Build and run `ctest -R "^(core\.archive_|core\.workspace_archive|test_workspace_archive|test_ws_cli)"`; record sizes and results in research.md

## Dependencies

T001-T003 first; US2 and US3 need only T002-T003; US1 needs all of them.

## Implementation strategy

MVP: the DEFLATE module and its vector and planted tests; then the archive integration.

## Phase 7: Convergence

- [X] T016 Record in research.md that the writer emits one final fixed-Huffman block for the whole entry rather than one per 64 KiB (fixed blocks have no size limit; output stays deterministic) per plan: writer decision (partial)
