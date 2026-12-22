# Tasks: Stored song request keeps chord snap, section tension and end tempo (MG-3846)

**Input**: Design documents from `specs/3846-mg-3846-song-request-keeps-all-fields/`
**Tests**: requested by AC-1 (byte-identical replay, old requests, planted drop of each field).

## Phase 1: Setup

- [X] T001 Register check program `request_fields_check` and CTest `core.export.request_keeps_fields` (PASS_REGULAR_EXPRESSION "request_fields_check: OK", TIMEOUT 300) in tests/generators/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 In `requestJsonImpl` write `tempoEnd` ("number, written when `tempoEnd` has a value"), a section entry's `tension` ("written when section i has a declared tension") and `chordSnap` ("object role name -> number, written when any role's roleParams has chord_snap"), each after the existing keys, in src/export/package.cpp
- [X] T003 In `requestFromImpl` read the three keys when present and numeric (absent or wrong type: unset; unknown role name: skipped), in src/export/package.cpp
- [X] T004 Name the kept fields in the comment above `requestToJson` in include/midigenesis/export/package.h

## Phase 3: User Story 1 - Replay a song made with the three fields (P1)

- [X] T005 [US1] Round-trip step: a request with chord snap 1 on the lead, a tension on every section and an end tempo reads back with equal values; the recomposed song's MIDI hash equals the original's, in tests/core_standalone/request_fields_check.cpp
- [X] T006 [US1] Manifest step: `reproduce(reproducibilityManifest(song, &request), hash)` is identical, in tests/core_standalone/request_fields_check.cpp
- [X] T007 [US1] Planted step: removing `tempoEnd`, every `tension` and `chordSnap` in turn from the stored JSON gives a request without that field and a different MIDI hash, in tests/core_standalone/request_fields_check.cpp

## Phase 4: User Story 2 - Old stored requests replay as before (P1)

- [X] T008 [US2] Old-text step: a request using none of the fields stores exactly a literal copy of the earlier text; that text reads back with no end tempo, no tension and no chord snap; partial tensions and chord snap 0 round-trip, in tests/core_standalone/request_fields_check.cpp

## Phase 5: Polish

- [ ] T009 Build mg_core_tests and run `core.export.request_keeps_fields` plus the existing reproduction and package checks touching `requestToJson` (label material, lyric prosody, compound metre, drums follow bass, verse theme reuse, export owner) through the tokens
- [X] T010 Interface-index check (no new schema literal, command or tool: 0 defects)

## Dependencies

T001-T004 → T005-T008 (one file, in order) → T009 → T010.

## Implementation strategy

US1 and US2 together form the MVP; one commit for the code, one for the check.
