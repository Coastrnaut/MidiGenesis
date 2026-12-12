# Implementation Plan: Scoped regeneration with locks, crossing notes, stale revision refusal and determinism

**Branch**: `round8/mg-1059-1071-regen` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1059-mg-1059-scoped-regeneration-locks-crossing-notes/spec.md`

## Summary

Make `edit::regenerateRegion` (src/generators/edit.cpp, unmoved by MG-1030) atomic and explicit: validate every track
and resolve every strategy before touching the song (`resolveStoredStrategy`, which replaces the silent engine
substitution at edit.cpp:144), protect notes that are outside the scope, note-locked, region-locked or in a locked
section, apply a same-pitch collision rule to fresh notes (shorten to the retained onset or leave out) and count every
clip, then post-check the result (no lock violation, nothing outside the scope changed). Add a core proposal value
(`ScopedProposal`: base token text, scope, result, report) and a canonical event hash, plus one workspace helper that
accepts a proposal through `WorkspaceService::commit` with the base token and a `DeclaredScope`. Tests: a Qt-free
`regen_scope_check` program (runner `mg_core_tests`) and a CMake driver that exports base/result SMF files and compares
them with the independent `mg_oracle_smf` (`--tuples`, `--spans`).

## Technical Context

**Language/Version**: C++20 (mg_core, Qt-free); CMake 3.25 script driver
**Primary Dependencies**: mg_core (generators registry, region_locks, time map, midi writer, workspace service and
MemoryWorkspaceStore, analysis findings location text from MG-1054); `mg_oracle_smf` (MG-1037) as a separate program
**Storage**: none in the product; tests write `.mid` files under the build tree only
**Testing**: new CTests `core.regen_scope_standalone` (product checks) and `core.regen_scope_oracle` (oracle compare);
targeted reruns: `unit.edit` (tests/unit/test_edit.cpp), variant job and studio regeneration tests, MG-1010 baseline
**Target Platform**: Windows x64 of record; Linux/macOS dev builds compile the same code
**Project Type**: core library change plus tests
**Performance Goals**: regeneration stays O(notes of selected tracks); no measurable change for a 16-bar song
**Constraints**: Qt-free core; no new module edge (generators -> analysis and workspace -> generators are already in
`tests/governance/r8/module-edges.tsv`); outputs of songs with no locks, no crossing notes and known engines stay
byte-identical except for collision handling (FR-010); implement only after MG-1030 and MG-1054 are converged
**Scale/Scope**: about 250 lines in edit.cpp/edit.h, about 60 in the workspace helper, about 500 lines of tests

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | Pass: Windows of record; no new toolchain. |
| II Local-first, offline, deterministic core | Pass: Qt-free, no network, deterministic hash per FR-007. |
| III Modular engines | Pass: no engine change; strategy resolution is one shared function. |
| IV Verified MIDI correctness | Pass: independent oracle reads exported files (tuples and strict pairing). |
| V Test-first | Pass: golden boundary table and planted cases written before the edit.cpp change (tasks order). |
| VI Honest, measurable quality | Pass: diversity is a count, never a ranking. |
| VII Provenance and privacy | Pass: synthetic songs only; no provider, no holdout. |

Post-design re-check: Pass (no new module edge, no Qt, no file IO in product code).

## Project Structure

### Documentation (this feature)

```text
specs/1059-mg-1059-scoped-regeneration-locks-crossing-notes/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/regen-scope.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/generators/edit.h        # RegenSpec unchanged fields; RegenScope, RegenReport (extended),
                                             # ResolvedStrategy, ScopedProposal, resolveStoredStrategy,
                                             # canonicalEventHash, checkScopedResult, proposeRegeneration,
                                             # makeScopedProposal, inScopeDifference
src/generators/edit.cpp                      # atomic regenerateRegion, collision rule, post-check
include/midigenesis/workspace/scoped_accept.h  # scopedChangeRequest, acceptScopedProposal (new)
src/workspace/scoped_accept.cpp              # (new) commit through WorkspaceService with token + DeclaredScope
src/orchestration/.../variant_jobs.cpp       # nativeVariantGenerator: unchanged call; codes surface as before
src/gui/mainwindow.cpp                       # regenerateSelection: unchanged call (copy-on-success), message only
tests/core_standalone/regen_scope_check.cpp  # (new) product checks, also writes base/result .mid for the oracle
tests/core_standalone/regen_scope/RegenScopeOracle.cmake   # (new) driver: mg_oracle_smf --tuples/--spans compare
tests/core_standalone/regen_scope/boundary_golden.txt      # (new) hand-written boundary events
tests/regen_scope.cmake                      # (new) registration; one include line in tests/CMakeLists.txt
tests/unit/test_edit.cpp                     # existing test kept; one added case for unknown recorded engine
```

**Structure Decision**: product code stays in the existing edit unit; the only new product file is the small workspace
helper (workspace already depends on generators). Tests follow the existing `mg_test_program(mg_core_tests ...)`
pattern and the MG-1038 driver style.

## Design

1. **Validation first (FR-005, FR-009)**: bad region, no tracks, unknown track, locked track, unreadable region locks
   (`regionLocksOf` error) and strategy resolution for every track run before any mutation. `resolveStoredStrategy`
   returns `{id, origin}`: explicit (checked against the registry, `regen.unknown_strategy`), recorded (`t.engine` known),
   role default (`t.engine` empty; the three existing defaults), else `regen.unknown_stored_strategy` naming the engine.
2. **Work on a copy**: build the result in a local `Composition next = c`; assign `c = std::move(next)` only after the
   post-check passes. This makes the direct function atomic without changing callers.
3. **Protected set (FR-002)**: per selected track, a note is retained when its onset is outside [a, b), it is locked, or
   its sounding interval overlaps a covering region lock with the notes kind or a locked section region
   (`lockedSectionRegions`). Clarification: section locks equal region locks.
4. **Collision rule (FR-004)**: retained notes of the track grouped by pitch (sorted intervals). Fresh notes in onset
   order: drop if onset outside [a, b); clip end to b (count `clipped`); if the fresh interval overlaps a retained or an
   already-accepted fresh interval of the same pitch: if it starts before that interval's onset and `onset_other -
   start >= 30`, end it there (count `shortened`), else leave it out (count `leftOut`).
5. **Post-check (FR-003, FR-011)**: `checkScopedResult(before, after, scope, extraProtected)`: region-lock violations
   (`regionLockViolations`), note-locked notes and protected notes identical, tracks/chords/controls/metadata outside
   the selected tracks identical, and every changed note in scope (same semantics as `ws::outOfScopeNoteIds`, computed
   locally). First failure → `regen.lock_violation` or `regen.outside_scope` with the MG-1054 location text
   (`analysis::locateNotes` + `locationText`).
6. **Canonical hash (FR-007)**: `canonicalEventHash(c, tracks)` - text lines `track <id>` then `<start> <duration>
   <pitch> <velocity>` per note sorted by those fields, sha256Hex over the LF-joined text; empty `tracks` = all tracks
   (used by MG-1060).
7. **Proposal (FR-006, FR-013)**: `ScopedProposal{baseToken, base, result, scope, report}`;
   `proposeRegeneration(base, token, spec)` copies, regenerates, fills the report; `makeScopedProposal(base, token,
   result, scope, extraProtected)` runs the post-check on any result (MG-1070/1071 use it). `ws::scopedChangeRequest`
   maps it to `ChangeRequest{branch, baseToken, proposed envelope with result score, kind ManualEdit, reason,
   scope text "regen T<ids> [a,b)", declaredScope{tracks, a, b}}`; `ws::acceptScopedProposal` commits and, on
   `ws.service.stale`, returns the same code with the message suffix "; regenerate on the current version".
8. **Diversity (FR-008)**: `inScopeDifference(a, b)` = size of the symmetric multiset difference of in-scope
   (start, duration, pitch, velocity) tuples per track.
9. **Callers (FR-010)**: variant generator and studio keep calling `regenerateRegion`; the studio's messages pass the
   new codes through `ui.regen`. No change to their copy-on-success behaviour.

## Tests (spec scenario → check)

| Scenario | Check |
|---|---|
| US1-1/2, SC-001 | `regen_scope_check ac01` builds the 4-track 16-bar song, regenerates lead bars 5-8, compares fields; writes `ac01_base.mid`, `ac01_out.mid`; driver compares oracle tuples outside [a,b) and locked tuples |
| US1-3 | planted one-tick change: `checkScopedResult` refuses `regen.outside_scope`; `acceptScopedProposal` refuses `ws.service.out_of_scope`; driver run on `ac01_planted.mid` must report the difference |
| US1-4 | locked track request → `regen.locked`, song bytes equal |
| US2, SC-002 | `ac02` fixture; boundary events compared with `boundary_golden.txt`; counts in report; oracle `--spans` pairs every note |
| US3, SC-003 | memory store workspace: propose at A, commit B, accept → `ws.service.stale` + regenerate hint, head hash equal; regenerate on B → commit with base B |
| US4, SC-004/005 | two equal runs same hash; locked role bytes equal; seed pair diversity count > 0 and no ranking field; unknown engine refused; empty engine → role default text |
| Edge: second-track failure | two tracks, second with unknown engine → error and input composition bytes unchanged |
| FR-010, SC-006 | `unit.edit`, variant and studio regeneration tests, MG-1010 musical baseline rerun unchanged |

## Complexity Tracking

No constitution violations.
