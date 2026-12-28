# Tasks: Off Windows, two programs of one person always see each other's lock

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/named-lock.md](contracts/named-lock.md)

**Boxes**: left open by the author; the lead has them ticked from outside. What was done and where the proof is stands at the end of each line once it is there.

## Phase 1: Setup

- [ ] T001 Register `core.posix_lock_folder` off Windows only in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Move the class unchanged from src/platform/platform_posix.cpp to src/platform/named_lock_posix.cpp and name the new file in the three lists of src/CMakeLists.txt; add src/platform/named_lock_posix.h with `lockFolder` and `makeLockFolder`, still answering with the old place, so that the tests compile and are red

## Phase 3: User Story 1 - Two programs never write at once (P1)

**Goal**: another `TMPDIR` changes nothing. **Independent test**: the parts "other TMPDIR" and "five programs count".

- [ ] T003 [US1] Write the parts "other TMPDIR" (100 tries; not set; a folder that doesn't exist), "end of the holder" and "five programs count" (5 x 40 = 200) in tests/core_standalone/posix_lock_folder_check.cpp
- [ ] T004 [US1] The fixed folder in src/platform/named_lock_posix.cpp (research R1, R2)

## Phase 4: User Story 2 - An older program still running is respected (P1)

**Goal**: old and new keep each other out. **Independent test**: the part "older program".

- [ ] T005 [US2] Write the parts "older program" (it holds; it lets go while the new one waits; the new one holds), "nothing stays held", "no file is left" (SC-004) and "old place not usable" in tests/core_standalone/posix_lock_folder_check.cpp
- [ ] T006 [US2] The second file in the old place in src/platform/named_lock_posix.cpp (research R3, R4), and the case that both places are the same folder

## Phase 5: User Story 3 - A folder that can't be trusted is not used (P2)

**Goal**: no lock in a place that others may change. **Independent test**: the part "untrusted folder".

- [ ] T007 [US3] Write the part "untrusted folder" (link, file, open to others, another user's, missing, two makers at once; and `acquire` with a link, a folder open to others, the administrator's `/tmp` and a missing folder), and the part "errors of the system" in tests/core_standalone/posix_lock_folder_check.cpp
- [ ] T008 [US3] The check of the folder in src/platform/named_lock_posix.cpp

## Phase 6: Polish

- [ ] T009 Show the test red with T001 to T003, T005 and T007 in place and T004, T006 and T008 missing. Log: [red-1d44dc7a68.txt](red-1d44dc7a68.txt), macOS, 2026-12-27. The `acquire` calls of T007 came later, after the lead's reading, and are not in it
- [ ] T010 The comment on the class in include/midigenesis/core/platform.h
- [ ] T011 Green: `core.posix_lock_folder` 100 times, then core and full suite on macOS
- [ ] T012 Write planted-fault.patch in this folder (AC-4). Written only; it is run after the owner's own yes and not before
- [ ] T013 Linux: built and tested by linux-ci on `integ/platforms` before the join (not possible on the Mac)
- [ ] T014 Windows: no difference in `git diff main -- src/platform/platform_windows.cpp src/platform/tree_runner_windows.cpp src/platform/file_identity_windows.cpp`, and the gate's tests

## Dependencies

T001 and T002 before all tests. T003, T005 and T007 before T009. T009 before T004, T006 and T008. T011 needs all code.

## Parallel work

None: one file of code and one of tests.

## Strategy

Stories 1 and 2 are delivered together only. Story 1 alone would let an updated program miss an older one that is still running.
