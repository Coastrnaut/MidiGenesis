# Composition state (MG-202)

`include/midigenesis/orchestration/state.h`, `src/orchestration/state.cpp`: part of mg_core (ADR 0003), so no Qt,
no network and no filesystem.

## Snapshots

`CompositionState::current()` returns a `std::shared_ptr<const Snapshot>`. A published snapshot is never modified.
Every role that reads the same sequence sees the same content:

| Field | Content |
|---|---|
| `sequence`, `parent` | 1 for the initial snapshot, +1 per committed revision |
| `contentRevision` | MG-159 project revision (`r1-` + SHA-256 of canonical plan + score JSON) |
| `project` | MGL plan + score of record |
| `motifs` | resolved themes, then phrases (MG-153 exact notes, identity, lineage) |
| `timeline` | total bars, PPQ, key, meters, tempos, sections (start bar, bars, energy, tension, lock) |
| `constraints` | intent constraints sorted by id (kind, value, hard/soft, owner, rationale) |
| `locks` | locked track names, note ids, chord indices, section labels |

`snapshotToJson` gives a canonical, deterministic JSON form for provenance and evidence. It contains no file paths
and no secrets.

## One change path

1. A role or the user builds a `ChangeRequest` with `requestOn(snapshot, author, kind)`. The kinds are transaction
   (MG-159 operations), plan revision, constraint update, lock update and revert.
2. `stage(request)` checks that the base sequence and revision are still current. It then validates the author and
   payload, applies the change to a private copy, runs the independent lock invariant (`lockViolations`) and
   returns a preview: the MG-159 score difference, changed constraint ids, changed locks and the result revision.
   Staging never changes the state.
3. `approve({pendingId, baseRevision, approver})` publishes the staged result as the next sequence, but only if the
   change is still current. If another change was committed first, the approval is refused with
   `orch.state.stale` and the pending change becomes `stale`; nothing is overwritten. `reject(pendingId)` discards
   a pending change.

Roles get snapshots only, never the state object, so a role has no way to approve. Only author `user` may change
locks or user-owned constraints. A role may change only the constraints it owns.

## Locks

On every path, locked tracks (by name), notes (by id), chords (exact event) and sections (by label) must stay
identical; only a user lock update can change them. This invariant runs in addition to the MG-157/MG-159 lock
rules. A plan revision that changes PPQ, tempo or meter is compiled fresh rather than over the old time map, so it
is refused whenever it would lose locked material.

## History and bounds

The history is append-only, with one record per revision: author, kind, rationale, approver, pending id and a
difference summary. A revert restores a retained revision's plan and score exactly, as a new revision. The bounds
are 64 pending changes, 32 retained snapshots (plus the initial and the current), 100,000 history records, 256
constraints and 2,000-byte rationales; exceeding any of them returns `orch.state.limit`.

## Error codes

`orch.state.stale`, `lock_violation`, `not_permitted`, `invalid_request`, `bad_constraint`, `mgl` (with MGL
diagnostics), `empty_change`, `limit`, `unknown_pending`, `not_pending`, `bad_approval`, `evicted`.

Tests: `test_orch_state`, `core.orchestration_standalone` (core-only preset).
