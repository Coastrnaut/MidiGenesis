# Implementation Plan: Chord symbols come back from a MIDI file

**Branch**: `feat/b1000-export-2` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A small module writes the chords as marked text events and reads them back; the export option switches the writing on, the import always reads.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: text events in the MIDI file

**Testing**: CTest: `backlog.cap_0173.ac06_chord_symbols_round_trip`; written and compiled, not run in this build phase

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with command lines

**Performance Goals**: not measurable beside an export

**Constraints**: opt-in; files without marks are read as before

**Scale/Scope**: songs up to the limits of the MIDI reader

## Constitution Check

- I (native toolchains, Qt-free core): the code is in the Qt-free core. Pass.
- II (offline, deterministic): no network; the same input gives the same bytes. Pass.
- III, IV (modules, MIDI correctness): the mark follows the form of the key text. Pass.
- V (test first): `backlog.cap_0173.ac06_chord_symbols_round_trip`, with planted faults; running is left to the final test run. Pass.
- VI (honest results): what is lost is listed. Pass.
- VII (privacy, provenance): a mark holds chord names and numbers only. Pass.

Re-checked after design: no violation.
