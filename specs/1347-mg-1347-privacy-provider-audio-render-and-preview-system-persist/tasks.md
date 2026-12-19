# Tasks: A SoundFont approval follows the file's content (MG-1347)

**Input**: Design documents from `specs/1347-mg-1347-privacy-provider-audio-render-and-preview-system-persist/`

**Tests**: requested by the acceptance item (test of record `backlog.cap_0061.ac01_revoke_soundfont_approval_content_ch`).

## Phase 1: Setup

- [X] T001 Read the current `fingerprint()` cache in src/qt/fluidsynth_loader.cpp and the swap note in tests/qt/test_fluidsynth_loader.cpp (no change)

## Phase 2: Foundational

- [X] T002 Declare `std::int64_t soundFontFingerprintReads();` (read-only count of full SoundFont reads for fingerprints) in include/midigenesis/qt/fluidsynth_loader.h

## Phase 3: User Story 1 - Swapped content is no longer approved (P1)

**Goal**: a content swap at the same path resolves as `soundfont.unapproved`.
**Independent test**: the new slot's swap loop.

- [X] T003 [US1] In src/qt/fluidsynth_loader.cpp make `fingerprint()` keep per path: size, modification time, creation time, metadata-change time, the time the fingerprint was taken and the info; reuse it only when "every stat field matches and takenAt >= modified + 2000 ms", otherwise read again and replace the entry; count every full read
- [X] T004 [US1] Add QtTest slot `revokeApprovalOnContentChange` to tests/qt/test_fluidsynth_loader.cpp: approve content A, then 50 repetitions of: write A (resolve: `fluidsynth.ok`), write same-size B and restore A's modification time (resolve: `soundfont.unapproved`, not FluidSynth, reason names B's fingerprint), manifest bytes unchanged; restoring A resolves approved again
- [X] T005 [US1] Register `backlog.cap_0061.ac01_revoke_soundfont_approval_content_ch` running `mg_qt_tests test_fluidsynth_loader revokeApprovalOnContentChange` (offscreen environment, RUN_SERIAL, timeout 600) in tests/fluidsynth/CMakeLists.txt

## Phase 4: User Story 2 - Unchanged files are not re-read needlessly (P2)

**Goal**: a settled unchanged file is fingerprinted once.
**Independent test**: read count unchanged by a second resolution.

- [X] T006 [US2] In the same slot in tests/qt/test_fluidsynth_loader.cpp: set an approved file's modification time 10 s in the past, resolve twice, assert `soundFontFingerprintReads()` grows by at most 1 for the first and 0 for the second

## Phase 5: Polish

- [X] T007 Replace the different-length workaround comment in `approvedSoundFontSelectsSampledBackend` (tests/qt/test_fluidsynth_loader.cpp) with a pointer to the MG-1347 rule
- [X] T008 Build `test_fluidsynth_loader` and `fake_fluidsynth`; run `ctest -R "backlog\.cap_0061\.|^test_fluidsynth_loader$"`; confirm the planted skip (reuse without checks) fails the slot, then restore

## Dependencies

T001 → T002 → T003 → T004/T006 → T005 → T007 → T008. US2 shares the slot with US1.

## Parallel Example

T005 (CMake) and T007 (comment) touch different files and can be done together after T004.

## Implementation Strategy

MVP is US1 (T001-T005); US2 and polish follow in the same change.
