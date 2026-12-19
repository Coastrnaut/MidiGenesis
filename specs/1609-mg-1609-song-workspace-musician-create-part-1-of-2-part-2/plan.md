# Implementation Plan: Arrange idea clips into a song form

**Branch**: `feat/w1-g006-workspace` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free `arrange` module resolves idea clips (version text + bar range) from the song workspace, lays out a form of slots
into named sections at consecutive bars, copies each clip's notes and chords into its section, reports the form letters and
stores the result as one version of a branch through the document bridge, prepared against the head the person saw.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new (mg_core arrange and workspace modules)

**Storage**: one manual-edit version by the person through `DocumentBridge::commitEnvelope`

**Testing**: CTest `backlog.cap_0223.ac02_clips_arranged_into_form` (mg_core_tests, Qt-free, in-memory workspace)

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: an arrangement of 64 slots of 16 bars with 1,000 notes each takes well under a second

**Constraints**: Qt-free core; offline; deterministic; refusals store nothing

**Scale/Scope**: one header, one source, one test

## Constitution Check

- I (Qt-free core): mg_core only. Pass.
- II (offline, deterministic): pure function of the clips and form. Pass.
- III, IV (modules, MIDI correctness): notes keep fields; starts move by whole bars of the song's metre. Pass.
- V (proportionate verification): one named test with planted layouts and refusals. Pass.
- VI (honest results): shortened notes are counted and reported. Pass.
- VII (provenance): the version reason names the clips and the form. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/arrange/clip_form.h, src/arrange/clip_form.cpp     # resolveClips, arrangeClips, storeClipArrangement
tests/core_standalone/clip_form_check.cpp, tests/workspace_alternatives.cmake
```

## Complexity Tracking

No violation.
