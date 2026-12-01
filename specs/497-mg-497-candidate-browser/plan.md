# Implementation Plan: MG-497 Candidate browser

**Branch**: `497-mg-497-candidate-browser` (worktree branch `worktree-agent-a32b142dbe05b8601`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free read model in `mg_core` (`include/midigenesis/orchestration/candidate_browser.h`,
`src/orchestration/candidate_browser.cpp`). `browseCandidates(song, sessions)` reads every `candidate.stored` event once
(one read snapshot, oldest first), loads each MG-363 record (hash-verified through the same parser), joins it with the
durable session task (MG-359: plan key, region, queue, session branch), the session's newest patch decision for that
candidate (MG-367..369 `sessionDecisions`) and the branch head token (stale), and labels the section from the base
version's sections. `filterCandidates(browser, filter)` is a pure intersection of optional task / branch / section /
provider / status values; `CandidateBrowser::facets()` gives the distinct sorted values. The undocked Qt
`CandidateBrowserPanel` shows five filter combo boxes, a row table and a text description, and emits
`candidateChosen(recordHash)` so the host can open the MG-455 proposal detail. Nothing writes.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel only.

**Primary Dependencies**: MG-363 candidate store (`candidateRecordFromJson`, event kind `candidate.stored`), MG-359
`SessionService` (`list`, `load`), MG-367 `sessionDecisions`, `WorkspaceService::branches/snapshot/snapshotAt`.

**Storage**: none new (reads events, blobs, sessions, tasks, revisions). No migration.

**Testing**: `core.candidate_browser` (Qt-free, every preset): shared mode fixture (`session_mode_fixture.h`), guided
session on main + collaborative session on a draft branch, candidates for intro, verse and chorus tasks, one approved,
one rejected, one revise, one stale, one free-standing candidate; field oracle against stored records; independent
filter oracle for every facet value and two combinations; reopen equality; zero writes; damaged record error;
500-candidate timing. `test_candidate_browser_panel` (offscreen): accessible names, filters drive rows, keyboard row
choice emits the record hash, empty text.

**Performance Goals**: 500 candidates listed < 2 s (measured and printed by the check).

**Constraints**: Qt-free, no network; read snapshots only; no provider attempt.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free deterministic core | Pass: read model in mg_core, deterministic order. |
| III Optional integrations / offline | Pass: no provider path is touched. |
| V Test-first | Pass: red log before implementation. |
| VI Honest claims | Pass: mock flag shown in words; status from durable decisions only. |
| VII Provenance | Pass: S880 registered. |
| Studio 2.0 single workspace service | Pass: reads through WorkspaceService/SessionService only; no competing store. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/candidate_browser.h, src/orchestration/candidate_browser.cpp
src/gui/candidate_browser_panel.{h,cpp}
tests/core_standalone/candidate_browser_check.cpp, tests/candidate_comparison.cmake (new, included from tests/CMakeLists.txt)
tests/gui/test_candidate_browser_panel.cpp
docs/round3/research/mg-497-candidate-browser.md, docs/research/{sources.json,source-register.md},
docs/round3/research/research-review.md, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

The candidate events and record blobs are read in one store read transaction which is released before sessions,
decisions and snapshots are read (adapters allow one open transaction). The panel calls the read model on the UI thread
(bounded by the event scan limit); no worker is needed for the measured size.

## Divergence note

The studio shell does not host the panel yet (undocked, like MG-454..456). Variant jobs (MG-457) are not on main yet;
their candidates will appear automatically because they use the same candidate events.

## Complexity Tracking

None.
