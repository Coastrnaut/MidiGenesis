# Implementation Plan: MG-367 Guided mode

**Branch**: worktree branch (spec dir `367-mg-367-guided-mode`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free guided-mode controller, `orch::GuidedMode` (`include/midigenesis/orchestration/guided_mode.h`,
`src/orchestration/guided_mode.cpp`), sits between the durable session (MG-359), the candidate store (MG-363) and the
person's document bridge (MG-326/MG-329). It adds no new storage and no new migration.

1. **Plan gate.** The plan digest is the SHA-256 of the canonical JSON of the session's MG-358 task graph. In a guided
   session, `checkTransition` refuses `queued -> ready` and `ready -> running` with `orch.guided.plan_pending` unless the
   newest plan decision for the current digest is an approval. `GuidedMode::transition` is the gated wrapper of
   `SessionService::transition`.
2. **Patch gate.** In a guided session `running -> succeeded` is refused with `orch.guided.approval_required` when the
   task has a stored candidate (MG-363 `listCandidates`); the task must go to `waiting_approval`.
3. **Decisions.** `decidePlan` and `decidePatch` accept only the person (`TaskActor::user()`), refuse closed sessions,
   and store one MG-338 decision record plus one `mode.decision` event (subject = session id, payload
   `mg.mode.decision/1`) in a single store write. `decidePatch`:
   - approve: MG-363 `approveCandidate` on a bridge attached to the session's target branch (compare-and-commit
     against the record's base token), then the MG-357 `approve` move, then the decision record with the result
     revision. When the head already holds the candidate content (a repeat after a crash) no second version is made.
   - reject: MG-357 `reject` move (task failed), decision; no version.
   - revise: MG-357 `revise` move (task queued), decision; no version.
4. **Status.** `status(session)` returns the plan digest, whether it is approved, the ordered decision log (replayed from
   the session's events) and the tasks waiting approval with their stored candidates.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; `static_assert` for constants.
**Primary Dependencies**: mg_core: `orch::SessionService`, `TaskGraph`, lifecycle, `orch::candidate_store`
(`listCandidates`, `loadCandidate`, `approveCandidate`), `ws::WorkspaceService`, `ws::DocumentBridge`, the store port
(`insertDecision`, `appendEvent`, `eventsFor`), `sha256Hex`.
**Storage**: existing `decisions` and `events` records; no migration.
**Testing**:
- `tests/unit/test_guided_mode.cpp` (QtTest harness, memory store): plan gate, actor refusals, three-candidate scenario
  (approve / reject / revise) with branch-head checks, stale approval refusal, crash-repeat idempotence, failed store
  commit, closed session, wrong session / wrong state candidate, decision log order.
- `tests/workspace_qt/test_guided_sqlite.cpp`: the decision log and plan approval across close and reopen of a SQLite
  workspace.
- `tests/core_standalone/guided_mode_check.cpp`: Qt-free end-to-end (plan gate + approval) registered in every preset
  including core-only.
**Constraints**: offline; no provider; the controller never dispatches; single writer via store transactions.

## Constitution Check

| Principle | How the plan meets it | Result |
|---|---|---|
| II (offline, deterministic core) | No network, no provider, injected clock | Pass |
| Studio 2.0 human control | Only the person approves; canonical change only via the person's compare-and-commit | Pass |
| Studio 2.0 durability | Decision record + event in one write; stale bases refused | Pass |
| V (test first) | Red-phase log in `.autonomy/evidence/MG-367/` before implementation | Planned |
| VII (privacy) | Decisions hold ids, hashes, labels and the person's rationale only | Pass |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/guided_mode.h
src/orchestration/guided_mode.cpp                 (+ src CMake source list)
tests/unit/test_guided_mode.cpp
tests/workspace_qt/test_guided_sqlite.cpp
tests/core_standalone/guided_mode_check.cpp      (+ tests/CMakeLists.txt registration)
docs/round3/research/mg-367-guided-mode.md        (sources S680, S681)
```

## Complexity Tracking

| Choice | Why | Simpler alternative rejected |
|---|---|---|
| Three ordered writes for an approval | The commit belongs to the person's bridge (MG-329 compare-and-commit) and the move to the session service; both are atomic and the repeat is idempotent | Re-implementing commit and transition inside one write would duplicate two owners' validation |
