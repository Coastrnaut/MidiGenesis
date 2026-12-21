# Implementation Plan: Shorten a song with a preview that keeps the peak

**Branch**: `feat/g-pianoroll-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free module `arrange/shorten` computes a shorten preview from a song, a target length in bars and an optional peak
section index (default: highest energy, first on a tie). It orders the candidate sections (never the peak or a locked
one; repeats of an earlier label first, latest first, then the rest latest first), and removes them one by one with the
MG-1160 section delete (`previewSectionEdit` with SectionOp::Delete) on a working copy until the length is at most the
target, tracking the original bar ranges and the notes each track loses (by onset in a removed range). The preview
lists removed bars (1-based inclusive), removed sections, per-track losses with role, and the length before and after;
the input song is untouched. `commitShorten` refuses a changed song (fingerprint) and otherwise installs exactly the
preview's result. The section inspector (SectionEditPanel) gains a shorten row: target bars, peak, Preview shorten
(shows the list) and Accept shorten (enabled only with a valid preview), committing through StudioDocument::apply as
one undo step.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the panel

**Primary Dependencies**: MG-437/MG-1160 section editing (delete, locks, fingerprint), track roles

**Storage**: none

**Testing**: `backlog.cap_0198.ac05_shorten_preview_lists_removed_bars` (Qt-free: list contents, song unchanged after
preview, peak kept, stale refusal, refusal codes, one UndoHistory undo); `gui.test_shorten_preview_panel` (panel row:
preview text shown before Accept is enabled, accept is one document undo)

**Target Platform**: all; Windows x64 record

**Project Type**: desktop application with Qt-free core

**Performance Goals**: at most one section delete per section

**Constraints**: mg_core Qt-free; whole sections only; the peak and locked sections never removed

**Scale/Scope**: songs up to a few hundred bars

## Constitution Check

- I (Qt-free core): module in mg_core arrange. Pass.
- II (deterministic): same song and request give the same preview. Pass.
- IV (MIDI correctness): removal through the validated section delete; locks fail closed. Pass.
- V (verification): planted six-section song, exact lists and byte-identical checks. Pass.
- Studio 2.0 rules: preview before change, stale refusal, one undo step. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/arrange/shorten.h, src/arrange/shorten.cpp
src/gui/section_edit_panel.h/.cpp                      # shorten row
tests/core_standalone/arrange_shorten_check.cpp, tests/arrangement.cmake
tests/gui/test_shorten_preview_panel.cpp
```

**Structure Decision**: a new small module beside section_edit; the panel is extended, no new window.

## Complexity Tracking

None.
