# Implementation Plan: The studio says after opening what it opened (MG-5377)

**Branch**: to be made after MG-4667 | **Date**: 2026-12-31 | **Spec**: [spec.md](spec.md)

## Summary

The document makes the MG-3054 report right after the person's choice in the question Recover song, and the summary begins with its text.

## Technical Context

C++20, Qt Widgets, no new dependency. Tests in the real window, offscreen, with a studio process that is killed.

## Constitution Check

- Qt-free core: the report stays in the core; only the time in words comes from the window. Pass.
- Offline: nothing is sent. Pass.
- The report reads only. Pass.

Checked again after the design (research.md, data-model.md, contracts): Pass, no violation.

## Decisions

- The report is made once, while the song is attached, and kept: making it each time the summary is asked for would describe a later state.
- `recovered` is the person's choice, not the state of the session.
- `newerVersion` and a failed check are passed on unchanged; the window adds no judgement.

## Project Structure

- src/workspace/recovery_report.cpp (the time in words from the caller)
- src/gui/document.cpp: `attachImpl` makes the report after the choice, `recoverySummary` begins with its text
- tests/gui/test_mg5377_recovery_summary.cpp; tests/gui/test_studio_recovery.cpp and test_recovery_approved_take.cpp run again
- docs/guides/professional.md, Recovery
