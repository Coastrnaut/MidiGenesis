# Implementation Plan: A safe export: muted tracks, notation, changed target

**Branch**: `feat/b1000-export-2` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The bundle and the plain exports drop muted tracks from a copy of the song. The score reader of MG-1603 finds the notation mistakes. The guided export compares the list that was shown with a new one before it writes.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: none

**Testing**: CTest: `backlog.cap_0174.ac01_full_song_export_excludes_muted`, `.ac02_musicxml_lint_reports_three_kinds`, `.ac03_export_target_rechecked_before_write`; written and compiled, not run in this build phase

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with command lines

**Performance Goals**: not measurable beside an export

**Constraints**: bytes without the option stay

**Scale/Scope**: songs up to the limits of the MIDI reader

## Constitution Check

- I (native toolchains, Qt-free core): the code is in the Qt-free core. Pass.
- II (offline, deterministic): no network; the same input gives the same bytes. Pass.
- III, IV (modules, MIDI correctness): the project is never changed. Pass.
- V (test first): `backlog.cap_0174.ac01_full_song_export_excludes_muted`, `.ac02_musicxml_lint_reports_three_kinds`, `.ac03_export_target_rechecked_before_write`, with planted faults; running is left to the final test run. Pass.
- VI (honest results): what is lost is listed. Pass.
- VII (privacy, provenance): names of tracks and files only, no path. Pass.

Re-checked after design: no violation.
