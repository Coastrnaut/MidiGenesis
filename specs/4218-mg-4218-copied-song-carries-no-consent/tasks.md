# Tasks: A copied, restored or archived song carries no provider consent (MG-4218)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/consent-place.md

## Phase 1: Foundational

- [ ] T001 Platform seam `fileIdentity(path)` and `comparablePath(path)` in include/midigenesis/core/file_identity.h, src/platform/file_identity_windows.cpp (file id and volume serial, opened without blocking other readers or writers) and src/platform/file_identity_posix.cpp (device and inode).
- [ ] T002 `SongPlace{pathKey, fileKey}` and `songPlaceOf(folder)` in include/midigenesis/workspace/consent_store.h and src/workspace/consent_store.cpp: "pathKey | SHA-256 hex of the song folder's comparable full path; empty for a song held in memory", "fileKey | SHA-256 hex of the identity of the folder's `workspace.sqlite`"; a folder without that file gives an empty place; an unreadable identity, or a file system error other than "not there", gives the error `ws.consent.place`.
- [ ] T003 `ConsentGrant.place` and `.file` read and written only when set ("64 hex characters each"); one grant per (project, anchor, scope, place) (src/workspace/consent_store.cpp).
- [ ] T004 `recordSongConsent(..., place)` and `findSongConsent(..., place, note)`: a placed grant covers only its place; other placed grants of the same song give note `moved` (same file) or `copy`; a placeless grant covers and is tied to the place when `allowImport` (src/workspace/consent_store.cpp).

## Phase 2: User Stories 1-3 (copies, restores and moves ask again) and 4 (ordinary work keeps the consent)

- [ ] T005 [US1] Command line: `consentRecord`, `cmdConsentRecord` and `consent show` pass `songPlaceOf(inv.projectDir)`; a place error is no consent (exit 8, `studio.consent.place`); `consent show` adds `note`; the provider refusal names the reason (src/cli/studio/studio_provider.cpp).
- [ ] T006 [US1] Window facade `ConsentStore::songGrant(song, scope, songFolder)`, the folder required (`ws.consent.place_required`), and `songGrantInMemory(song, scope)` (include/midigenesis/qt/consent.h, src/qt/consent.cpp). Test: `cli.r6_consent_single_store` mode `cross`.
- [ ] T007 [P] [US1] Test `cli.consent_place` (tests/cli/studio/consent/consent_place_check.cpp, registered in tests/cli/studio/consent/consent.cmake) over real song folders and a scratch store, through `studio consent record|show` and a mock provider call: C1 folder copy, C2 backup and restore, C4 archive export and import, C5 restore into the original folder after it was removed, C6 rename (note `moved`); the original keeps its consent where it is still there (C1, C2, C4); consenting again in the copy leaves the original's grant. Planted: a check that ignores the place lets the C1 copy through.
- [ ] T008 [P] [US4] Same test: edits saved and reopened, a reopen after an unclean close, and a placeless grant (written as the previous build wrote it) keep covering the original and get its place; a dry run writes no place.
- [ ] T009 [US1] The store holds no path text after every case of T007 and T008 (same test).

## Phase 3: Polish

- [ ] T010 The consent paragraph of docs/cli/README.md: tied to the song's folder and file; a copy, restore, unpacked archive or moved song asks again with a note; the limitation for copies made before this change.
- [ ] T011 Existing consent tests still pass: `cli.r6_consent_single_store`, the MG-2443 consent merge check (`backlog.r8_170.ac01`), the studio parity checks (`governance.r6_cli_parity`, `cli.r6_parity_execute`).

## Dependencies

T001 → T002 → T003 → T004 → T005/T006 → T007..T009; T010 any time.

## Test regex

`^(cli\.consent_place|cli\.r6_consent_single_store|backlog\.r8_170\.ac01|governance\.r6_cli_parity|cli\.r6_parity_execute)$` (names checked with `ctest -N` before the run).

## Phase 5: Lead rulings after the second reading (2026-12-22)

- [ ] T012 Narrow the erase: recording in a copy never removes an old consent without a place (FR-005); the version 1 import replaces only the same place's grant (src/workspace/consent_store.cpp). Test: cli.consent_place, song H (planted: the first build's erase) and song U (the documented limit).
- [X] T013 Rule FR-011: `ws::oldSongConsentMayCover(scope)` (include/midigenesis/workspace/consent_store.h), used by findSongConsent. Test: cli.r6_consent_single_store mode `place`. -> done: cli.r6_consent_single_store passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [ ] T014 FR-012: `platform::fileIdentity(path, bool* complete)` adds the creation time (Linux statx, macOS st_birthtimespec; src/platform/file_identity_posix.cpp; Windows complete); SongPlace::fileKnown; `consent show` adds `place_file` (src/cli/studio/studio_provider.cpp, schema and generated command catalog). Test: mode `place` through `ws::setSongFileIdentityForTest`; the POSIX code is compiled and run only on the Linux and macOS CI.
- [ ] T015 FR-013: `studio.consent.place` for show, send and record. Test: mode `place`.
- [ ] T016 SC-003: the song's writer ended during a draft, then reopened (tests/cli/studio/consent/consent_place_check.cpp, fifth argument midigenesis_ws_mcp).
- [ ] T017 The consent paragraph of docs/cli/README.md: which commands tie an old consent, a copy carries it until then, the rule for real scopes, `place_file`.

## Phase 6: Reader round 3 (2026-12-23)

- [ ] T018 FR-008, FR-013: `songPlaceOf` gives `ws.consent.place` for every file system error other than "not there" (src/workspace/consent_store.cpp, test hook `ws::setSongFileStatusForTest` in include/midigenesis/workspace/consent_store.h). Test first: `cli.r6_consent_single_store` mode `place` (no type, unknown type: show, send and record refused, the store unchanged; a missing file is no error) and mode `cross` (a folder without a database gives no grant). Planted: planted-4218-place-error.patch (every error is "no place", as before) and planted-4218-folder-without-database.patch, both in MidiGenesis-tmp/spec-handover; logs in MidiGenesis-tmp/spec6-logs.
