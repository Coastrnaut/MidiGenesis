# Implementation Plan: Locks by track identity, not track name

**Branch**: `feat/mg-829-locks-by-track-id` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/829-mg-829-locks-by-track-identity-not-track-name/spec.md`

## Summary

Close RP-178 F2-02 (docs/lab/eng-support/bug-audit/area-2-workspace.md): `orch::lockViolations`
(src/orchestration/state.cpp, formerly line 337) finds the after-version of a locked track with `findTrack(name)`, the
first track of that name, so two tracks with the same name freeze each other and a tempo-only change is refused. The
fix identifies tracks by their stable track id (`Track::id`, already part of the composition JSON since schema v1),
falls back to stored-order identification for tracks without a usable id, names violated tracks by name and position,
detects lock changes per track id in the workspace service and the document bridge, lets composition-state lock edits
name a track by id (refusing an ambiguous name), and repairs missing or duplicated track ids in stored order when a
legacy file is imported into a workspace. No stored data, envelope hash, lock summary or schema changes.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)

**Primary Dependencies**: mg_core only (core, orchestration, workspace); no Qt, no network

**Storage**: workspace store (SQLite or in-memory reference store) is untouched; no schema or blob change

**Testing**: three Qt-free check programs in the `mg_core_tests` runner, registered in tests/workspace/CMakeLists.txt

**Target Platform**: Windows x64 (windows-msvc-release; the gate also builds windows-msvc-core-release)

**Project Type**: desktop studio + CLI/MCP over a Qt-free core library

**Performance Goals**: lock check stays linear in tracks plus notes (one id map per version; no quadratic name scans
beyond the per-track occurrence count, which is O(tracks^2) worst case with tracks <= a few hundred)

**Constraints**: Qt-free core, offline (zero outbound connections, 0 USD), no new diagnostic codes, existing lock
summaries and envelope hashes unchanged, src/midi/smf.cpp not touched (slot-3 owns it)

**Scale/Scope**: about 5 source files changed, 3 new test programs plus a shared fixture header

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | pass: MSVC + CMake presets only |
| II Local-first, offline, deterministic core | pass: Qt-free mg_core code; no network; deterministic id assignment in stored order |
| III Modular engines | pass: no engine change |
| IV Verified MIDI correctness | pass: SMF import unchanged (already one id per track, names kept); verified by test |
| V Test-first | pass: three named tests written first, fail before the fix (duplicate-name scenarios, ambiguity refusal, import repair) |
| VI Honest quality | pass: no metric or listening claim |
| VII Provenance, privacy, license | pass: fixtures are built in-test from synthetic notes and the product's own MGL example; no credentials |
| Studio 2.0 durable composition / human control | pass: lock rules strengthened; only the person changes locks; stored versions never rewritten |

Re-check after design: unchanged (pass).

## Design

### D1 Track identity (orchestration, `state.h`/`state.cpp`)

- `trackIdentityKey(const Composition&, std::size_t index)`: `trackid:<id>` when the track id is non-zero and unique
  among the song's tracks; otherwise `trackname:<name>#<k>` where k is the 1-based occurrence of the name among the
  song's tracks (stored order).
- `lockedTrackKeys(const Composition&)`: the identity keys of the locked tracks (a set).
- `trackLockKey(const Composition&, std::size_t index)` (the violation key): `track:<name>` when the name is unique in
  the song, otherwise `track:<name>#<position>` (1-based position in stored order).

### D2 lockViolations matching (FR-001..FR-004)

For each locked track b at index i of `before`, find its counterpart in `after`:
1. id usable in `before` (non-zero, unique) and exactly one `after` track has that id: that track.
2. else, the name is unique in `before` and in `after`: the track of that name (legacy behaviour, keeps existing tests).
3. else, the id is not usable: the k-th track with that name in `after`, where k is b's occurrence among same-named
   tracks of `before` (stored-order identification, FR-002).
4. else no counterpart (a violation).
A violation is reported unless exempt; exempt matches the violation key, the identity key, or `track:<name>` when the
name is unique in `before`. Violation key per D1. Note, chord, section and region checks are untouched.

### D3 Refusal text (FR-004)

`describeLockViolations` (src/core/region_locks.cpp) appends ` (track <n> of <total>)` to every `track:` key it can
resolve in `before` (exact unique name, else `<name>#<n>` suffix whose position holds that name). Existing substrings
(`track:<name>`) stay, so existing message tests still match.

### D4 Lock-change detection (FR-005)

src/workspace/service.cpp and src/workspace/document_bridge.cpp: `lockKeys` gets the score as well and adds
`lockedTrackKeys(score)` to the summary keys. A lock or unlock of one of several same-named tracks therefore changes
the key set (needs kind `lock_change` by the person) and the person's unlock exempts exactly that track's identity
key. Lock summaries stored in envelopes keep their names (hash stability).

### D5 Composition-state lock edits (FR-006)

`LockEdit` gains `StableId trackId = 0`. For `LockTarget::Track`: trackId != 0 selects the one track with that id
(none or several: `orch.state.invalid_request`); otherwise the name must match exactly one track (several:
`orch.state.invalid_request` "track name '<n>' matches <k> tracks; name the track by id"). `locksChanged` records the
violation key (D1); the exempt list additionally gets the identity key.

### D6 Import repair (FR-007, FR-008, Q1)

`assignMissingTrackIds(Composition&)` in core (score.h/score.cpp): first raises `nextId` above every id used by
tracks and notes, then, in stored order, gives every track whose id is 0 or repeats an earlier track's id a fresh
`allocateId()`. Returns the count; 0 means the song is unchanged. Called in `finish()` of
src/workspace/legacy_import.cpp (project file, MIDI file, journal imports into a new workspace). SMF import already
assigns one id per track and keeps duplicate names (src/midi/smf.cpp untouched). Songs already stored in a workspace
are not rewritten; the workspace already refuses zero and duplicated track ids (`score.duplicate_id` in the envelope
validation), so stored versions always carry distinct ids and open with the same locks; D2 rule 3 serves songs held
in memory without ids (other lockViolations callers, legacy documents before import). Found during implementation:
an id-less legacy project file could not be imported at all before (refused by that validation); the repair also
fixes that.
- D4 addendum (found during implementation): the person's gesture that renames a locked track changed the name-based
  summary and was exempted as a lock change. The service now exempts track locks by identity key only (summary
  `track:` keys never exempt), so a rename of a locked track is refused (US1 AS3).

## Files

- include/midigenesis/core/score.h, src/core/score.cpp: `assignMissingTrackIds`
- include/midigenesis/orchestration/state.h, src/orchestration/state.cpp: identity helpers, `lockViolations`,
  `LockEdit::trackId`, `applyLockEdits`
- src/core/region_locks.cpp: refusal text with position
- src/workspace/service.cpp, src/workspace/document_bridge.cpp: per-track lock keys
- src/workspace/legacy_import.cpp: import repair
- tests/r6/locks_identity/fixtures.h (shared fixtures), lock_by_track_id_check.cpp, lock_duplicate_names_check.cpp,
  lock_id_migration_check.cpp
- tests/workspace/CMakeLists.txt: registration of `core.r6_lock_by_track_id`, `core.r6_lock_duplicate_names`,
  `core.r6_lock_id_migration`

## Data and fixtures

- RP-178 duplicate-name song: two tracks both named Piano (channels 0 and 1, four notes each), built in-test; also
  round-tripped through SMF export/import to show the import keeps names and gives distinct ids.
- Canon fixture with a renamed track: the product's own MGL example `theme_development` (tracks LEAD and ECHO),
  compiled offline, with ECHO renamed LEAD and the second LEAD locked.
- Fixture constraints: no credentials, tokens or personal data; no copied music (synthetic notes and the product's own
  example only); temporary files are written under the system temp folder and removed by the test.
- Legacy fixtures: the duplicate-name song with every track id 0 (saved as a project file in a temporary folder) and
  with a duplicated id; and the same id-less song committed to an in-memory workspace.

## Evidence

`.autonomy/evidence/MG-829/lock-identity.md`: commands, exit codes, log sha256 and revision of the count check, the
named-test run and the full Release ctest. Core-release build and tests: skipped in the slot (B6, the gate covers).

## Assumptions

- The composition JSON already stores `id` for every track (schema v1), and every product path that creates tracks
  allocates one, so no numbered migration is needed (Q1); only legacy or hand-written documents lack ids.
- The `track:<name>` violation key stays for unique names so every consumer of violation keys (result ingestion,
  templates, MCP, recording) keeps its text; shared names get `track:<name>#<position>`.
- A deleted-and-re-added locked track with a unique name keeps the legacy name fallback (D2 rule 2).
- No new diagnostic codes: `ws.service.locked`, `ws.service.not_permitted`, `orch.state.lock_violation`,
  `orch.state.invalid_request` are reused.
- Core-release is not built in the slot (B6); the lead's gate covers it.

## Known issues

- LOW (analyze D1): the slot builds and tests Release only; Debug and the Qt-free core-release build/tests run in
  the lead's gate and CI (owner decisions B6 and 2026-12-04).
- LOW (analyze F1): the spec says "track identity", the plan and code say track id (`Track::id`); same concept.

## Project Structure

### Documentation (this feature)

```text
specs/829-mg-829-locks-by-track-identity-not-track-name/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/lock-identity.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/core/score.h          src/core/score.cpp          src/core/region_locks.cpp
include/midigenesis/orchestration/state.h src/orchestration/state.cpp
src/workspace/service.cpp  src/workspace/document_bridge.cpp  src/workspace/legacy_import.cpp
tests/r6/locks_identity/   tests/workspace/CMakeLists.txt
```

**Structure Decision**: existing mg_core modules; tests in the Qt-free `mg_core_tests` runner.

## Complexity Tracking

No constitution violations.
