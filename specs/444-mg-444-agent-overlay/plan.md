# Implementation Plan: MG-444 Agent overlay

**Branch**: `444-mg-444-agent-overlay` (worktree branch `worktree-agent-a3139ac6dc0c37cfe`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free read model `include/midigenesis/arrange/agent_overlay.h` / `src/arrange/agent_overlay.cpp`:
`buildAgentOverlay(base, baseToken, session, candidates)` (pure) diffs each candidate score against the base by stable
track/note ids into (track, section) cells plus a harmony row (-1) and a new-tracks row (-2), attaches session
proposals to their stored candidates by revision id, places tasks only through proposals of the same role and lists
everything else as unscoped with an honest note. `agentOverlayFor(service, "main")` reads the main head
(`snapshot`), the latest checkpoint's draft bundle (`latestDrafts` -> `composer.session` -> `parseSessionRecord`) and
the heads of non-archived draft branches authored by `agent:*` (`branches`, `snapshot`, parent `snapshotAt` for
staleness) - read snapshots only. The undocked Qt `AgentOverlayPanel` shows the grid (QTableWidget, accessible cell
text), a detail list with real ids for the selected cell and the unscoped list.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel.

**Primary Dependencies**: MG-322 service (read APIs), MG-328 `latestDrafts`/`DraftBundle`, MG-330 `SessionRecord`,
MG-329 `saveCandidate` (draft branches, author agent:<role>) used by tests to create real candidates.

**Storage**: none (read only).

**Testing**: `core.agent_overlay` (Qt-free, in-memory store): candidates created with `saveCandidate` (workbench role)
and a session record saved with `saveDraft` holding tasks and proposals pointing at a real candidate; per-cell counts
vs hand-computed values; ids equal the created ones and resolve via `snapshotAt`; stale marking; missing candidate;
task coverage by role and "scope not recorded"; person-made alternative branches excluded; unreadable session record
reported; no "%" in any text; branch heads, version count (`history`) and latest checkpoint unchanged after reading.
`test_agent_overlay_panel` (Qt, SQLite workspace via StudioDocument): grid size, cell text, `selectCell` returns the
stored ids, legacy message, names.

**Constraints**: no writes, no network, no percentages.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core, offline | Pass. |
| V Test-first | Pass. |
| VI Honest quality (no invented progress) | Pass: stored status words and exact counts only. |
| VII Provenance | Pass: S622 registered. |
| Studio 2.0 (real provenance, no invented progress) | Pass. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/arrange/agent_overlay.h, src/arrange/agent_overlay.cpp
src/gui/agent_overlay_panel.{h,cpp}
tests/core_standalone/agent_overlay_check.cpp, tests/arrangement.cmake, tests/gui/test_agent_overlay_panel.cpp
docs/round3/research/mg-444-agent-overlay.md, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

UI thread; read snapshots only.

## Complexity Tracking

No violations.
