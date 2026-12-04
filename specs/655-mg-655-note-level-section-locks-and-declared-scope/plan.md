# Implementation Plan: Note-level section locks and declared scope

**Branch**: `feat/mg-655-note-locks` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/655-mg-655-note-level-section-locks-and-declared-scope/spec.md` (MG-655, R6-029).

## Summary

Section locks protect notes on every path (whole-score commits, agent proposals, selective merges); commits may declare
their scope and are refused when notes outside it change; incoming notes a merge drops because they clash with locked
material are reported. Lock enforcement stays in `src/workspace/service.cpp` (commit path) and
`src/workspace/selective_merge.cpp` (merge path), both over the lock types in `include/midigenesis/core/region_locks.h`.
The shared note-level check goes into the new file `src/workspace/scope_check.cpp` (header
`include/midigenesis/workspace/scope_check.h`) and is called from both paths. Core tests commit whole scores, agent
proposals and selective merges that touch locked notes and check refusal and the dropped-note report.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: none new; mg_core only (core, workspace modules)

**Storage**: unchanged. The declared scope is a request field, never stored; lock metadata keeps its stored form.

**Testing**: Qt-free `mg_core_tests` programs registered as CTest `core.r6_section_lock_notes` and `core.r6_declared_scope`
(PASS_REGULAR_EXPRESSION `<name>_check: OK`), running in every preset including core-only.

**Target Platform**: Windows x64 (windows-msvc presets)

**Project Type**: desktop application with a Qt-free core library

**Performance Goals**: the shared check is linear in the number of notes of the two versions (one map per version); no
measurable change to commit latency on fixture songs.

**Constraints**: Qt-free core (mg_core), offline, zero outbound connections, 0 USD; no new exit codes; existing
diagnostic codes keep their meaning; new diagnostic codes `ws.service.scope`, `ws.service.out_of_scope`,
`ws.merge.out_of_scope`.

**Scale/Scope**: songs up to the envelope limits already enforced by the workspace.

## Design

1. `region_locks.h` (core): add `lockedSectionRegions(const Composition&)` returning one `RegionLock` span per locked
   section with a valid bar range (start = barToTick(startBar), end = barToTick(startBar + bars), all tracks, all kinds,
   `scope = "section"`, `reason = label`), and `noteSoundsIn(const Note&, const RegionLock&)` (sounding interval
   `[start, start + max(duration, 1))` overlaps `[l.start, l.end)`). The existing commit-path rule (orch::lockViolations,
   FR-006 of Round 5) already uses the same bounds; these helpers expose the grain for the per-note checks.
2. `scope_check.h/.cpp` (workspace):
   - `DeclaredScope { tracks; optional begin, end; }`, `kMaxDeclaredScopeTracks = 256`.
   - `validateDeclaredScope(scope, before, after)`: `ws.service.scope` for one bound only, negative start, end <= start,
     more than 256 tracks, duplicate tracks, or a track id present in neither version.
   - `changedNoteIds(before, after)`: note ids added, removed, moved (start, track) or altered (any field), sorted.
   - `outOfScopeNoteIds(before, after, scope)`: changed notes whose before and after versions both lie outside the scope
     (a note is in scope when it is on a declared track and its start lies in the range; FR-005).
   - `lockedSectionNoteChanges(before, after)`: per locked section of `before` (by label), the changed note ids whose
     before or after version sounds inside it.
   - `noteInLockedSection(sections, note)` for the merge path.
   - `describeNoteIds(ids)`: "12, 13, ..." with at most 20 ids plus "(+N more)".
3. Commit path (`service.cpp`, `prepare`): `ChangeRequest` gains `std::optional<DeclaredScope> declaredScope`. After the
   existing lock check, a refusal that names a `section:` item appends the note ids from `lockedSectionNoteChanges`
   (FR-002). When `declaredScope` is set: validate (`ws.service.scope`), then refuse `ws.service.out_of_scope` with the
   listed note ids when `outOfScopeNoteIds` is non-empty (FR-006). Absent = unchanged behaviour (FR-008).
4. Merge path (`selective_merge.cpp`): `CurrentLocks` gains the locked-section spans of the target version; a note whose
   current or incoming version sounds inside one is locked (FR-003), so its incoming change becomes a `locked` conflict.
   `StagedMerge` gains `droppedNotes`: ids of note conflicts with reason `locked` (sorted, unique). After building the
   result the merge scope is checked with `outOfScopeNoteIds(current, proposed, {scope.tracks, scope.begin, scope.end})`,
   ignoring notes of tracks the merge removed (track removal is a track-level item), and refused with
   `ws.merge.out_of_scope` (FR-009). The existing `ws.merge.locked` guard stays as the backstop (SC-002).
5. Tests: `tests/core_standalone/r6_section_lock_notes_check.cpp` and `r6_declared_scope_check.cpp`, registered in
   `tests/CMakeLists.txt` with the MG-647 `core.r6_*` pattern, using `MemoryWorkspaceStore`, `DocumentBridge` and
   `stageMerge`/`commitMerge`. Fixtures are built in code (workspace fixtures with locks: two tracks, 8 bars, locked
   section "chorus" at bars 3-4).

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native Windows toolchain | Pass: MSVC + CMake presets, no new dependency |
| II Local-first, offline, deterministic core | Pass: Qt-free mg_core code, no network, deterministic order of reported ids |
| III Modular engines, safe integrations | Pass: no provider path touched |
| IV Verified MIDI correctness | Pass: no MIDI or note data is rewritten; old projects keep bytes and hashes (FR-010) |
| V Test-first, evidence-backed | Pass: named tests written first, evidence under `.autonomy/evidence/MG-655/` |
| VI Honest claims | Pass: moves no claim reason; informs C07-R3/R4 only |
| VII Provenance, privacy, license | Pass: no credentials, no transcripts, MIT unchanged; no attribution |
| Studio 2.0 single service | Pass: both paths go through the one workspace service and one shared check |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/655-mg-655-note-level-section-locks-and-declared-scope/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/scope-check.md
└── checklists/requirements.md, build.md
```

### Source Code (repository root)

```text
include/midigenesis/core/region_locks.h        # + lockedSectionRegions, noteSoundsIn
src/core/region_locks.cpp                      # implementation of the two helpers
include/midigenesis/workspace/scope_check.h    # new: DeclaredScope and the shared check
src/workspace/scope_check.cpp                  # new
include/midigenesis/workspace/service.h        # ChangeRequest::declaredScope
src/workspace/service.cpp                      # commit path calls the shared check
include/midigenesis/workspace/selective_merge.h # StagedMerge::droppedNotes
src/workspace/selective_merge.cpp              # merge path calls the shared check
tests/core_standalone/r6_section_lock_notes_check.cpp
tests/core_standalone/r6_declared_scope_check.cpp
tests/CMakeLists.txt                           # registers core.r6_section_lock_notes, core.r6_declared_scope
```

**Structure Decision**: single project; new code in the existing Qt-free `core` and `workspace` modules (picked up by the
module source glob after re-running `cmake --preset windows-msvc`).

## Assumptions

- A1: The note grain of a locked section is the sounding-interval overlap of the region locks (MG-443), the same bounds
  orch::lockViolations already uses for section material at commit.
- A2: The declared scope governs notes only; track headers, controller events, chords, sections, constraints and the
  plan remain governed by locks alone.
- A3: A note is in scope when either its before or its after version is on a declared track with its start in the range
  (the existing merge-scope rule), so a move across the scope boundary counts as in scope.
- A4: The declared scope is not persisted; the existing free-text `scope` field is still recorded with the version.
- A5: CLI and MCP parameters for the declared scope belong to R6-067 (edit-op and lock commands); this feature provides
  the service field they call. No CLI exit code is added.
- A6: Merge `droppedNotes` lists note ids of `locked` note conflicts (incoming change not taken). Renumbered incoming
  notes are never dropped by this feature.
- A7: Track removals applied by a merge are track-level items; the merge scope guard ignores the notes of a removed track.
- A8: Ids in refusal messages are capped at 20 plus a count, to keep messages bounded.

## Known issues

- MGL `replaceRegion` still drops new notes that overlap a same-pitch note without reporting them (inventory C07-R4);
  that path is in `src/mgl/`, outside this feature's file list; left for a Round 6 follow-up.

- /speckit-analyze round 1 (LOW, E2): FR-011 (offline, Qt-free) has no dedicated test; it holds by construction (mg_core
  code without network) and is proven by the gate's core-release build and `governance.qt_free_core`.

## Complexity Tracking

No constitution violations.
