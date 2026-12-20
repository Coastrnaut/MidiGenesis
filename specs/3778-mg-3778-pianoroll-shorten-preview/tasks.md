# Tasks: Shorten a song with a preview that keeps the peak (MG-3778)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/shorten.md](contracts/shorten.md)

**Tests**: requested by the ledger acceptance (`backlog.cap_0198.ac05_shorten_preview_lists_removed_bars`).

## Phase 1: Setup

- [X] T001 Confirm the reuse points (read only): previewSectionEdit/SectionOp::Delete in include/midigenesis/arrange/section_edit.h, tl::songFingerprint, roleName in include/midigenesis/core/score.h, SectionEditPanel in src/gui/section_edit_panel.h

## Phase 2: Foundational (Qt-free)

- [X] T002 Add include/midigenesis/arrange/shorten.h and src/arrange/shorten.cpp: songLengthBars ("max(end of last section, bar holding the end of the last note), at least 1"), defaultPeak ("highest energy, first on a tie"), previewShorten (candidate order repeats-first latest-first then latest-first; never the peak or a locked section; repeated section delete on a copy; removed bars "1-based inclusive, ascending, adjacent ranges merged"; per-track losses with role), commitShorten (shorten.stale_preview), ShortenPreview::text()

## Phase 3: User Story 1 - see what a shorter song loses (P1)

- [X] T003 [US1] Write tests/core_standalone/arrange_shorten_check.cpp (planted six-section song: list contents, song byte-identical after preview, commit equals preview, peak bars and notes kept, one UndoHistory undo, stale refusal, refusal codes) and register `backlog.cap_0198.ac05_shorten_preview_lists_removed_bars` in tests/arrangement.cmake
- [X] T004 [US1] SectionEditPanel (src/gui/section_edit_panel.h/.cpp): shorten row (target bars, peak, "Preview shorten", "Accept shorten" enabled only with a valid preview), previewShorten/commitShorten methods, list in the summary, any document change discards the preview ("The shorten preview is out of date.")
- [X] T005 [US1] Write tests/gui/test_shorten_preview_panel.cpp (offscreen): preview text shown and song unchanged, Accept disabled before preview and after a document change, accept is one document undo

## Phase 4: Polish

- [X] T006 Dropped-list row for the new core test (tests/governance/gate_core_step/core-step-dropped-tests.tsv)
- [X] T007 Build mg_core_tests and mg_studio_tests through the build token; run `backlog.cap_0198.ac05|core.section_edit|gui.test_(shorten_preview|section_edit)_panel`
- [X] T008 Re-run the targeted tests after the final `git merge main`

## Dependencies

T002 → T003, T004 → T005; T006-T008 last.

## Parallel example

T003 while T004 is written.

## Implementation strategy

MVP = the Qt-free preview and commit with the acceptance check; then the inspector row.
