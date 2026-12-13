# Implementation Plan: What a song keeps through export and import

**Branch**: `feat/b1000-export-2` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Roles are written with the marks of MG-1527 and read back by channel. The production export sorts bank selects before programs when a map is used. Solo is never read by an export; a test holds that. A report file is added on request. The guided export gets one check box.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: text events; an optional report file

**Testing**: CTest: `backlog.cap_0177.ac01_chord_map_and_roles_round_trip`, `.ac02_bank_select_kept_after_reorder`, `.ac03_solo_does_not_change_export`, `.ac05_plain_mid_export_report`, `.ac06_export_report_names_revision`, `.ac07_file_list_follows_track_choice`, `backlog.cap_0178.ac02_ai_marks_round_trip`; written and compiled, not run in this build phase

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with command lines

**Performance Goals**: not measurable beside an export

**Constraints**: bytes without the options stay

**Scale/Scope**: songs up to the limits of the MIDI reader

## Constitution Check

- I (native toolchains, Qt-free core): the code is in the Qt-free core. Pass.
- II (offline, deterministic): no network; the same input gives the same bytes. Pass.
- III, IV (modules, MIDI correctness): a program change needs its bank first. Pass.
- V (test first): `backlog.cap_0177.ac01_chord_map_and_roles_round_trip`, `.ac02_bank_select_kept_after_reorder`, `.ac03_solo_does_not_change_export`, `.ac05_plain_mid_export_report`, `.ac06_export_report_names_revision`, `.ac07_file_list_follows_track_choice`, `backlog.cap_0178.ac02_ai_marks_round_trip`, with planted faults; running is left to the final test run. Pass.
- VI (honest results): what is lost is listed. Pass.
- VII (privacy, provenance): the AI mark holds no prompt, path or person; the report holds no path. Pass.

Re-checked after design: no violation.
