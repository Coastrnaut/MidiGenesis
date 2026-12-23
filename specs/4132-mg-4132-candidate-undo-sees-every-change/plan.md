# Implementation Plan: Undo of a kept candidate never drops a later change without a word (MG-4132)

**Branch**: `fix/mg-4132-4133-candidates` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4132-mg-4132-candidate-undo-sees-every-change/spec.md`

## Summary

Undo and the check before Apply compare the current song with the candidate's result (Undo) or base (check) in
everything except the id counter, not in notes only. A new Qt-free function lists the kinds that differ (fixed order:
notes, articulation, controllers, tempo or metre, key, sections, chords, tracks, locks, other; for Undo then also plan and
intent constraints, twelve words in all) and the refusal
`candidate.stale` names them. Before a button outside the editor writes the song, the unsaved edits are saved through one
step of the document, and edits that can't be saved stay (FR-007; research.md R8 to R10). The stored note hashes (`baseHash`, `resultHash`) and the record text of every existing
record stay as they are; the record gains an optional `resultContent` hash only for candidates that change something
besides notes (MG-4133 shares this design; see research.md R2). Apply itself (CandidateFlow::apply, MG-4146) is not
touched: it calls the store's check, which changes here.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)

**Primary Dependencies**: mg_core (Qt-free) for the store and the comparison; Qt 6 Widgets for the Kept candidates tab
(CandidateFlowPanel), which shows the store's refusal as it does today.

**Storage**: the project's saved candidate records (mg.candidate/2 JSON, written by CandidateFlow); one optional field.

**Testing**: core.candidate_records (tests/core_standalone/candidate_record_check.cpp), core.candidate_flow
(tests/core/test_candidate_flow.cpp), a new offscreen studio test (tests/gui/test_candidate_every_change_gui.cpp) and
the chart patch check used by `studio chart patch` (tests/mgl/chart_patch_check.cpp).

**Target Platform**: Windows x64 (record), Linux and macOS through CI.

**Project Type**: desktop studio with a Qt-free core.

**Performance Goals**: one whole-song comparison per Undo or check (two JSON serialisations of a song); negligible next
to the commit that follows.

**Constraints**: mg_core stays Qt-free; old records keep their ids and hashes byte for byte; no change in Apply.

**Scale/Scope**: src/generators/candidate_record.cpp/.h, src/orchestration/candidates/candidate_flow.cpp (JSON writer
and reader only), tests above.

## Constitution Check

- I Native toolchains: unchanged build; no new dependency. PASS
- II Offline deterministic core: the comparison is pure and deterministic, in mg_core without Qt. PASS
- III Modular: the store stays in generators; the GUI only shows the store's words. PASS
- IV MIDI correctness and locks: lock changes now block an Undo that would drop them (fail closed). PASS
- V Honest verification: one test per kind on the person's way (offscreen Kept candidates tab), each with planted
  faults recorded in research.md. PASS
- VI/VII: no claims, no data, no licence change. PASS

Post-design re-check: PASS (the design adds one function family, one optional record field and no new public command).

## Project Structure

### Documentation (this feature)

```text
specs/4132-mg-4132-candidate-undo-sees-every-change/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/candidate-store-whole-song.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/candidate_record.h   # songChanges, songChangeText, songContentHash; resultContent
src/generators/candidate_record.cpp                 # store, check, undo, restore use the whole-song rule
src/orchestration/candidates/candidate_flow.cpp     # resultContent written and read (optional); apply untouched; undo
                                                    # compares the plan and the intent constraints too
include/midigenesis/workspace/autosave.h, src/workspace/autosave.cpp   # FR-007: edits kept after a refused or failed save
src/gui/document.h, src/gui/document.cpp            # FR-007: flushKeeping, storePendingEdits, notSavedWords, undo
src/gui/studio_shell.cpp, mainwindow.cpp, develop_idea_panel.cpp, panels.cpp   # FR-007: the buttons and their words
tests/core_standalone/workspace_autosave_check.cpp, tests/gui/test_refused_edit_stays.cpp, tests/gui/test_composer_session.cpp   # FR-007
tests/core_standalone/candidate_record_check.cpp    # core cases, AC-4 record text golden
tests/core/test_candidate_flow.cpp                  # save and reopen with and without resultContent
tests/gui/test_candidate_every_change_gui.cpp       # new: the Kept candidates tab, one case per kind (AC-1..3, AC-5)
tests/mgl/chart_patch_check.cpp                     # the shared rule on the command line's patch path
```

**Structure Decision**: the rule lives in the store (mg_core) so every caller (studio tab, AI verb panel, chart patch on
the command line, MCP) gets it at once.

## Complexity Tracking

None.
