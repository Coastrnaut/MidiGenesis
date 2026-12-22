# Implementation Plan: See the diverse candidate archive in the studio and open each member as a draft

**Branch**: `feat/g-splits-3` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3853-mg-3853-mg-2012-candidate-archive-view/spec.md`

## Summary

MG-2012 added `orch::chooseDiverseArchive` (members, left-out with reason, similarity matrix). This feature adds two
small Qt-free helpers beside it, `orch::describeDiverseArchive` (the view's rows in words: place, highest similarity to
another member, the left-out reason and the place of the member it is like) and `orch::openArchiveMember` (re-reads a
member's draft branch and refuses with `archive.moved` when its head is no longer the record's version), a shared test
fixture that stores a not_draft record (a candidate record whose branch is the main branch), and the studio view in the
candidate browser panel: "Choose unlike candidates" with a similarity limit, a table of members and left-out rows, and
"Open as draft", which asks the host to switch the studio to the member's branch through the window's existing branch
switch (compare dock signal, studio shell connection). Nothing is written by choosing or opening.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake presets
**Primary Dependencies**: mg_core (orchestration candidates, analysis diversity, workspace), Qt 6 Widgets (studio only)
**Storage**: workspace store, read only; the fixture writes a record blob, patch blob and candidate.stored event the same
way the store does (test code only)
**Testing**: CTest: one Qt-free core check (`core.candidate_archive_view`), one offscreen Qt slot
(`gui.candidate_browser.unlike_archive`)
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: desktop app over one Qt-free core
**Performance Goals**: choosing over 100 shown candidates stays within the library's 1 s bound
**Constraints**: Qt-free core; offline; existing MG-1456 archive table and its test unchanged; no schema literal
**Scale/Scope**: 2 library helpers, 3 controls and 1 table, 1 signal through the compare dock

## Constitution Check

- I. Native toolchains: no new tool or dependency. PASS
- II. Offline, deterministic core: helpers are pure reads; the same input gives the same rows. PASS
- III. Modular engines: the rule stays in chooseDiverseArchive; the helpers only describe and re-check. PASS
- IV. MIDI correctness: no MIDI change. PASS
- V. Proportionate verification: one core check, one GUI slot, a planted fault (a left-out row shown as a member). PASS
- VI. No unsupported claims: similarity is described as shared note lines, never quality. PASS
- VII. Provenance: rows name record hash, branch and version. PASS
- Studio 2.0: opening a draft branch uses the existing branch switch; nothing is promoted or written. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3853-mg-3853-mg-2012-candidate-archive-view/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/archive-view.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/candidate_archive.h   ArchiveViewRow, describeDiverseArchive, openArchiveMember
src/orchestration/candidates/candidate_archive.cpp      their definitions
tests/core_standalone/candidate_archive_fixture.h       shared fixture: song, stored lines, storeNotDraftRecord
tests/core_standalone/candidate_archive_view_check.cpp  core.candidate_archive_view
tests/core/CMakeLists.txt                               registration
src/gui/candidate_browser_panel.{h,cpp}                 Choose unlike candidates, Similarity limit, table, Open as draft,
                                                        signal draftOpenRequested(branch)
src/gui/compare_dock.{h,cpp}                            forwards draftOpenRequested
src/gui/studio_shell.cpp                                connects it to MainWindow::switchBranchInteractive(branch)
tests/gui/test_candidate_browser_panel.cpp              slot unlikeArchive
tests/qt/CMakeLists.txt                                 gui.candidate_browser.unlike_archive
tools/repo_check/data/ux/capability-map.md              rows for the new controls
```

**Structure Decision**: the archive view lives in the existing candidate browser (it already shows candidates and the
MG-1456 report archive), so no new window, dock or IA entry is needed; only control rows in the capability map.

## Complexity Tracking

No violations. The not_draft fixture writes a record whose branch is main through the store's own write transaction,
because no product path stores such a record (the fixture exists to reach that reason, as the ledger asks).
