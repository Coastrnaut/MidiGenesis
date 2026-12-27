# Implementation Plan: Resume choice with thumbnails and a legend that match the screen

**Branch**: `feat/mg-3940-3946-studio-parts` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3940-mg-3940-studio-resume-thumbnail/spec.md`

## Summary

Put a resume choice in front of the session controls bar's Resume (MG-459). The choice lists each resumable task of the
session as a thumbnail drawn when it opens (mark, name, role, runs started), sized by the size class of the available
screen, with a legend of exactly the marks drawn. Resume runs the existing `SessionControls::resume` only; Not now
changes nothing. No core change, no provider.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: Qt 6 Widgets (studio only); mg_core orchestration types (`SessionView`, `SessionTaskView`,
`TaskState`) read-only
**Storage**: none new (reads the saved session through `SessionService::load`)
**Testing**: QtTest offscreen, new `tests/gui/test_resume_choice.cpp` (picked up by the tests/gui glob into
mg_studio_tests); planted SQLite session as in `tests/gui/test_session_controls_bar.cpp`
**Target Platform**: Windows x64 of record; Linux and macOS builds unchanged
**Project Type**: desktop application (studio)
**Performance Goals**: the choice opens in under 200 ms for 50 tasks (drawing 50 small images)
**Constraints**: mg_core stays Qt-free (all new code in src/gui); no outbound connection; no resend
**Scale/Scope**: one dialog, one bar change, one studio-shell wiring line

## Constitution Check

- I Native toolchains: MSVC + CMake, no new tool. PASS
- II Local-first, offline, deterministic core: no core change, no network. PASS
- III Modular engines, safe optional integrations: studio-only widget; the bar keeps working without the source seam. PASS
- IV MIDI correctness: no MIDI change. PASS
- V Proportionate verification: one offscreen test file covering every FR and SC. PASS
- VI Honest quality, no unsupported claims: thumbnails show saved state only, no invented progress. PASS
- VII Provenance, privacy, licence: no data leaves the machine. PASS
- Studio 2.0 (durable composition, human control): resume stays the person's explicit action; no automatic resend. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3940-mg-3940-studio-resume-thumbnail/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/resume-choice.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/resume_choice.h, resume_choice.cpp   # new: item list, size class, thumbnail drawing, legend, dialog
src/gui/session_controls_bar.h, .cpp         # Resume goes through the choice when an items source is set
src/gui/studio_shell.cpp                     # wires the items source from SessionService::load
tests/gui/test_resume_choice.cpp             # new offscreen test
```

**Structure Decision**: studio-only change in src/gui; the source files are globbed by src/gui/CMakeLists.txt and the
test by the tests/gui glob, so no CMake edit is needed.

## Design

1. `resumableItems(const SessionView&)`: tasks in queue order whose `TaskState` is Queued, Ready, WaitingApproval,
   Interrupted or Uncertain; each with key, role, state and runs started (history transitions whose target is Running).
2. `sizeClassFor(std::optional<QSize> available)`: compact (< 1024 wide), regular (1024-1919), wide (>= 1920); no value:
   regular. `thumbnailSize(cls)`: 96x54, 160x90, 240x135.
3. `markFor(TaskState)`: NotStarted (Queued, Ready), WaitingApproval, Interrupted, Uncertain; each with a distinct shape
   (circle outline, hourglass, broken bar, question mark), a short text and a meaning.
4. `drawThumbnail(item, size)`: a QImage of that size with the mark's shape, the short name and the runs-started count.
5. `ResumeChoiceDialog`: a scroll area of thumbnails (QLabel with the pixmap, accessible name "<name>: <state>"), a count
   line, the size-class line, the legend (one row per distinct mark, in mark order), Resume and Not now buttons (Not now
   default). Read-only accessors for tests: `thumbnailCount()`, `thumbnailSizes()`, `legendEntries()`, `sizeClassText()`.
6. `SessionControlsBar`: `setResumeItemsSource(std::function<Result<std::vector<ResumeItem>>(const SessionId&)>)`,
   `setAvailableScreenSource(std::function<std::optional<QSize>()>)` (default: the available geometry of the screen at
   the window centre), `setResumeChooser(std::function<bool(ResumeChoiceDialog&)>)` (default: `exec() == Accepted`).
   `resume()`: with a source, build the items; none: status "Nothing to resume." and return false; else show the choice;
   Not now: status "Nothing was resumed." and return false; Resume: the existing `controls_.resume` path.
   Without a source the bar behaves as before (existing tests and callers).
7. studio_shell.cpp: set the items source from `s.sessions.load(sid)`.
