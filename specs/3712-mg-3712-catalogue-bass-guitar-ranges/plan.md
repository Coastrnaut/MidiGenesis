# Implementation Plan: GM bass and guitar catalogue ranges (MG-3712)

**Branch**: `feat/mg-3712-catalogue-ranges` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Add a second, range-only list of catalogue entries in src/theory/voice_counterpoint_instruments.cpp for the 12
uncatalogued General MIDI guitar and bass programs. Program lookups (`instrumentForTrack`, so `instrumentInSong` and the
range gate) and name lookups (`findInstrument`) search the existing list first, then the new one; the orchestrator's
range review uses the same program lookup. `instruments()` (the list generation, mutations, the editor and arrangement
names read) is unchanged (FR-009). Tests: a new Qt-free check with planted notes at both ends of each new range and one
semitone beyond, gate text, unchanged existing entries; the MG-618 check's "uncatalogued bass program" examples move
from 39 (now catalogued) to 87.

## Technical Context

**Language/Version**: C++20, Qt-free core (mg_core_theory, mg_core_analysis)
**Testing**: new `core.mg_3712_catalogue_ranges` (Qt-free check program); existing `gate_reasons_check`, theory,
analysis, chart and gate suites
**Constraints**: existing entries and `instruments()` unchanged; no generation change; ranges cited (research.md)

## Constitution Check

- Qt-free core: only src/theory and src/orchestration (already core-side) change. PASS
- Evidence and provenance: every range cites an outside reference; no song-tuned values. PASS
- No fabricated listening or metric claims: the equivalence check reports measured equality only. PASS

## Project Structure

```text
include/midigenesis/theory/theory.h                    # declare gmRangeInstruments()
src/theory/voice_counterpoint_instruments.cpp          # the 12 entries; lookups search both lists
src/orchestration/orchestrator.cpp                     # program lookup through instrumentForTrack
tests/core_standalone/catalogue_ranges_check.cpp       # planted notes, gate text, unchanged entries
tests/core_standalone/gate_reasons_check.cpp           # uncatalogued-program examples 39 -> 87
tests/core/CMakeLists.txt                              # registers core.mg_3712_catalogue_ranges
```

## Equivalence check (FR-006, outside the repository)

`studio metrics batch --all` with `MidiGenesis-tmp/lakh-run/bin-d9a2b42187` (before) and this branch's build (after) on
the first 200 data rows of `lakh-run/select/sample1000.tsv` and the 200 `funk/music-work/v4-plan/parents-v4/<NNN>/song.mid`
files; outputs in the agent's scratch folder; the metric columns are compared; the committed result
(`evidence/equivalence.md`) holds only "equal" or the changed metric ids with the reason, plus the fix35 count.
If tables differ, the main drop build-proto-08098016e is scored too, to separate MG-3712 from other commits since d9a2b42.
