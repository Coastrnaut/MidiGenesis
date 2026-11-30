# Tasks: MG-318 Stable workspace identity

**Input**: specs/318-mg-318-stable-workspace-identity/ (plan, spec, research, data-model, contracts/identity-api.md)
**Tests**: required, written first (constitution V).

## Phase 1: Setup

- [X] T001 Add `workspace` to MG_CORE_MODULES in src/CMakeLists.txt and create include/midigenesis/workspace/ and src/workspace/

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/core_standalone/workspace_identity_check.cpp covering every contract function (see US phases) and printing `workspace_identity_check: OK`
- [X] T003 Register `workspace_identity_core_check` and CTest `core.workspace_identity_standalone` (PASS_REGULAR_EXPRESSION) in tests/CMakeLists.txt
- [X] T004 Red phase: configure and build the check without the headers; save .autonomy/evidence/MG-318/red-phase-build.log

## Phase 3: User Story 1 - identity survives rename and export/import (P1)

- [X] T005 [US1] Implement Uuid (toString lowercase 8-4-4-4-12, parse case-insensitive refusing nil/max/version != 7/variant != RFC with `ws.id.*` codes) and Id<K>/aliases/parseAnyId with prefixes wsp brn rev ses tsk att cnd prp dec evt chk in include/midigenesis/workspace/ids.h and src/workspace/ids.cpp
- [X] T006 [US1] Implement ProjectIdentity (title 1..256 bytes, no control chars; schema `mg.workspace.identity/1`), newProjectIdentity, renamed, identityToJson/identityFromJson, stampProjectId/projectIdOf with key `workspace.projectId` in src/workspace/ids.cpp
- [X] T007 [US1] Test: rename keeps id/createdAt; JSON text round trip byte-identical; saveProject/loadProject of a stamped score preserves the ID; unstamped -> absent; malformed stamp -> error; same title twice -> different IDs; stamping does not change the canonical MIDI bytes (constitution II)

## Phase 4: User Story 2 - concurrent sessions never collide (P1)

- [X] T008 [US2] Implement IdGenerator (mutex, last value, 74-bit increment on non-increase with carry into the timestamp, injectable clock/random, `ws.id.random_unavailable`) and processIdGenerator in src/workspace/ids.cpp
- [X] T009 [US2] Test: 8 threads x 25,000 -> 200,000 distinct valid IDs; frozen and backwards clocks -> strictly increasing; random failure -> typed error; kind mismatch parse -> `ws.id.kind`; std::hash usable in unordered_set

## Phase 5: User Story 3 - UTC timestamps (P2)

- [X] T010 [US3] Implement UtcTime, formatUtc, parseUtc (`ws.time.syntax|offset|range`), utcNow in include/midigenesis/workspace/utc_time.h and src/workspace/utc_time.cpp
- [X] T011 [US3] Test: epoch, 2000-02-29, 2024-12-31T23:59:59.999Z, max 9999-12-31T23:59:59.999Z round trips; known value 1700000000000 -> 2023-11-14T22:13:20.000Z; refusals for +02:00, February 30, month 13, missing millis, year 10000, lowercase z

## Phase 6: Polish

- [X] T012 Build Release (Debug skipped per lead speed rule 2026-11-30) (/W4 /WX), targeted ctest, core-only configure/build/ctest; logs to .autonomy/evidence/MG-318/
- [X] T013 Commit MG-318 scoped

## Dependencies

T001 -> T002 -> T003 -> T004 -> (T005 -> T006 -> T007), (T008 -> T009), (T010 -> T011) -> T012 -> T013.
T010 precedes T006 (ProjectIdentity uses UtcTime).

## Implementation strategy

MVP = US1 + US2 (both P1); US3 is needed by US1's createdAt so it is implemented first in practice.
