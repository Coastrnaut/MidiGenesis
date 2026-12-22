# Implementation Plan: MG-2544 Find a passage version by section

**Branch**: `feat/spec-ahead-6` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add a section choice and a list of stored passage versions to the MG-499 side-by-side roll panel. The list reads the song workspace's draft lines (read only), keeps the versions whose changed notes all start inside the chosen section's bars of their own base song, and shows a chosen one beside that base through the panel's existing read-only `present` path.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (studio window slot)
**Primary Dependencies**: `ws::WorkspaceService` (`branches()` service.h:273, `snapshot`, `snapshotAt`), `ws::BranchRecord` (store.h:50-58: `kind`, `head`, `forkedFrom`, `archived`), `ws::RevisionRecord` (store.h:60-72: `author`, `reason`, `sequence`), `roll::diffProposal` (pianoroll/proposal.h:51; `ProposalEntry::before/after.start`), `Section` (score.h:76-85), `TimeMap::barToTick` (core/time.h:82)
**Storage**: none new; reads only
**Testing**: Qt Test, offscreen, in `tests/gui/test_side_by_side_panel.cpp` (globbed into mg_studio_tests, tests/qt/CMakeLists.txt:521-524)
**Target Platform**: Windows x64 (record), Linux and macOS CI
**Constraints**: no write of any kind; no provider; no metric rows
**Scale/Scope**: about 3 h; split line in spec Clarifications Q3

## Where the versions come from (read against the code)

- `studio part alternatives` (src/cli/studio/studio_part.cpp:57-76, 136-160) stores each version with `ws::saveCandidate` (include/midigenesis/workspace/workbench_bridge.h:54-59): one `agent_patch` revision by `agent:<role>` on a new draft branch forked at the head, with the reason "<part> bars <a>-<b>, seed <n>".
- The panel today (src/gui/side_by_side_panel.h:23-70, .cpp:75-135) shows an orchestration candidate by record hash (`showCandidate`) or two songs (`showSongs`); both end in `present`, which builds both scenes, keeps both rolls read only (`roll::ReadOnlyEditSink`) and syncs the viewports.
- The panel is built in the Compare dock (src/gui/compare_dock.cpp:69-71) with the window's song workspace.

## Design

1. New public type and function in src/gui/side_by_side_panel.h (the panel is the only reader):
   `struct SectionVersion { QString branch, revision, baseRevision, reason; bool olderBase = false; };`
   `Result<std::vector<SectionVersion>> sectionVersions(ws::WorkspaceService& song, const std::string& sectionLabel);`
   Rule (data-model.md): every branch with `kind == Draft`, `!archived`, `head` and `forkedFrom` set, `head != forkedFrom`, head revision author starting with `agent:`; base = `snapshotAt(*forkedFrom)`, version = `snapshotAt(*head)`; the section with that label in the base song gives `[barToTick(startBar), barToTick(startBar + bars))`; `diffProposal(base, version)` must be non-empty and every entry's `sortTick()` (and for Changed entries also `before.start`) must lie in that range. `olderBase` = the base revision's branch head differs from `forkedFrom`. Ordered by head revision `sequence` (oldest first).
2. Panel widgets (below the labels, above the rolls): `QComboBox` `sectionVersionsSection` (accessible name "Section"), filled with the section labels of the main branch head in song order; `QListWidget` `sectionVersionsList` (accessible name "Stored versions of this section"); an empty-state text "No stored versions for this section." in the list's place; for a classic song without workspace the panel is never built (compare_dock.cpp:69 needs `s.song`), so nothing is added there.
3. Choosing a row (`itemActivated`: Return or double-click; `currentRowChanged` does not show, so arrow keys only move) calls new `showSectionVersion(const SectionVersion&)`: `snapshotAt` both revisions, then `present(base, version, tr("Base: version %1"), tr("Candidate: %1%2").arg(reason, olderBase ? tr(" (made on an older version of the song)") : ""))`; `record_` cleared and Promote disabled (Promote acts on orchestration candidate records only; a draft-line version is approved through the existing proposals review, `studio proposals`), and the status says so.
4. Song kinds: song workspace only. Classic `.mgproj`: no panel (unchanged). No edit path is used: nothing goes through `roll::applyEdit`, `StudioDocument::apply` or the workspace service's commit; both rolls keep the read-only sink.

## Constitution Check

- Qt-free core: no core change; the GUI reads existing core APIs. PASS
- Offline, no provider, no spend, mocks never count as real models: no provider is involved. PASS
- Locks and approvals: nothing is written; approval stays explicit. PASS
- Stored songs replay unchanged; a missing field takes the old route: no stored format changes; a draft without `forkedFrom` is skipped. PASS
- No metric registry rows, nothing the CHART reads. PASS
- Accessibility: keyboard reach and accessible names; text, not colour, carries the older-base cue. PASS

## Project Structure

```text
src/gui/side_by_side_panel.h / .cpp        # SectionVersion, sectionVersions, the two widgets, showSectionVersion
tests/gui/test_side_by_side_panel.cpp      # new slot sectionVersions
tests/qt/CMakeLists.txt                    # backlog.r8_271.ac01
```

## Complexity Tracking

None.
