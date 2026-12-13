# Implementation Plan: What a MusicXML score lost

**Branch**: `feat/b1000-export-2` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The score is read back and compared note by note with the song.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new

**Storage**: none

**Testing**: CTest: `backlog.cap_0500b.ac01_musicxml_round_trip_losses`; written and compiled, not run in this build phase

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with command lines

**Performance Goals**: not measurable beside an export

**Constraints**: the score writer stays as it is

**Scale/Scope**: songs up to the limits of the MIDI reader

## Constitution Check

- I (native toolchains, Qt-free core): the code is in the Qt-free core. Pass.
- II (offline, deterministic): no network; the same input gives the same bytes. Pass.
- III, IV (modules, MIDI correctness): notes are compared by pitch, start and length. Pass.
- V (test first): `backlog.cap_0500b.ac01_musicxml_round_trip_losses`, with planted faults; running is left to the final test run. Pass.
- VI (honest results): what is lost is listed. Pass.
- VII (privacy, provenance): names of tracks only. Pass.

Re-checked after design: no violation.
