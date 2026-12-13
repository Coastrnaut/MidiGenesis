# Implementation Plan: Open a MusicXML score as a song

**Branch**: `feat/b1000-export-2` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A small XML reader without any outside access and a score reader that turns parts into tracks.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: none

**Testing**: CTest: `backlog.cap_0220.ac04_musicxml_import_round_trip`, `core.musicxml_import`; written and compiled, not run in this build phase

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with command lines

**Performance Goals**: not measurable beside an export

**Constraints**: no new library; hostile files are refused

**Scale/Scope**: songs up to the limits of the MIDI reader

## Constitution Check

- I (native toolchains, Qt-free core): the code is in the Qt-free core. Pass.
- II (offline, deterministic): no network; the same input gives the same bytes. Pass.
- III, IV (modules, MIDI correctness): ties, meter and divisions are read as the standard says. Pass.
- V (test first): `backlog.cap_0220.ac04_musicxml_import_round_trip`, `core.musicxml_import`, with planted faults; running is left to the final test run. Pass.
- VI (honest results): what is lost is listed. Pass.
- VII (privacy, provenance): a score can hold names; they stay in the song. Pass.

Re-checked after design: no violation.
