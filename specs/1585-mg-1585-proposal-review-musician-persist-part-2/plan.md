# Implementation Plan: Arrangement templates keep the tempo map of placed sections (MG-1585)

**Branch**: `feat/w1-g029-proposal-review` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

`arrange::adaptToTemplate` (MG-442, src/arrange/templates.cpp) resets the result's time map to the song's starting tempo
and drops every later tempo change with a notice. Instead, for each placed template section it sets the tempo in force
at the source section's start at the placement start, and for each repeat copies the source's interior tempo changes at
the same offset (skipping those at or after the template section's end). Points equal to the tempo already in force are
not added, so a single-tempo song keeps one point (FR-004). The input song is const and untouched (FR-003). The
dropped-tempo notice becomes "N tempo change(s) carried with their sections" when N > 0 (FR-005).

## Technical Context

**Language/Version**: C++20, Qt-free mg_core (arrange)
**Testing**: new Qt-free check `template_tempo_check`, registered as `backlog.cap_0211.ac02_template_keeps_tempo_ramp`
in tests/core/CMakeLists.txt.
**Constraints**: deterministic; no change for single-tempo songs.

## Constitution Check

- II Deterministic offline core: pure function. PASS
- IV MIDI correctness: tempo points through TimeMap::setTempoMicros. PASS
- V Proportionate verification: one check program. PASS

## Project Structure

```text
src/arrange/templates.cpp                        # carry tempo per placement; notice
tests/core_standalone/template_tempo_check.cpp   # the ledger test
tests/core/CMakeLists.txt                        # registration
```
