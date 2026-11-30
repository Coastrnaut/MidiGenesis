# Implementation Plan: MG-250 Genre profiles

**Branch**: `worktree-agent-aa44ac3a3bebcdf89` (spec dir `250-mg-250-genre-profiles`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free genre profile catalog to `mg_core` (`mg::gen::genreProfiles()`): the 10 historical MG-060 presets
(unchanged, read from `genrePresets()`) followed by 42 new profiles across seven families (electronic 10, acoustic 6,
jazz 7, classical 7, ambient 4, experimental 6, popular 2). Each profile is a composable `GenrePreset` (tempo range,
key/mode, inline form, grammar, harmonic rhythm, groove, humanization, roles with existing engines) plus family,
metre, rhythmic-feel text, harmonic-tendency text and a source note. `findPreset` falls back to the catalog so the
song engine, CLI `--preset` and AI plan validation accept new ids; `genrePresets()` stays exactly 10 entries so
the frozen baseline is untouched. A 12-field categorical descriptor proves distinctness (Hamming >= 4 for every pair involving a new profile; one frozen historical pair, classical~piano_solo, is a pinned exception at 3).
Tests first: catalog shape and counts, family minimums, documentation completeness, forbidden phrases,
distinctness with closest pairs, two-seed bounded deterministic composition of every new profile in its own
metre, historical presets unchanged, typed unknown-id error, doc coverage.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: `mg_core` song engine (`composeSong`, `findPreset`, `parseForm`), generator registry, groove templates, harmonic grammars
**Storage**: none (static table in code); user doc `docs/guides/genre-profiles.md`
**Testing**: new QtTest `test_genre_profiles`; existing `test_song`, baseline (`core.*`) unchanged
**Target Platform**: Windows 11 x64 (Debug, Release, Qt-free core)
**Project Type**: library + CLI + desktop
**Performance Goals**: each compose < 20 s Debug (measured); whole test suite target < 120 s Debug
**Constraints**: no new strategies (catalog count unchanged); no edits to strategy sources, registry, GUI, AI, MGL; offline; deterministic
**Scale/Scope**: 42 new profiles, 52 total

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| I Native Windows, core without Qt | new files `src/generators/genre_profiles.cpp`, `include/midigenesis/generators/genre_profiles.h`; one-line fallback in `song.cpp::findPreset` | PASS |
| II Deterministic, offline core | seeded song engine; no I/O | PASS |
| IV Verified MIDI correctness | validation + MIDI round trip per profile | PASS |
| V Test-first | red build recorded before the header exists | PASS (planned) |
| VI Honest claims / no artist imitation | forbidden-phrase test; "general practice convention" labels; no authenticity claim | PASS |
| VII Provenance | register ids only (no new sources, offline) | PASS |
| Historical gates | `genrePresets()` unchanged (10); frozen baseline and fixture hashes untouched | PASS |

Post-design re-check: PASS.

## Design

- `GenreProfile { GenrePreset preset; family; meterNumerator/Denominator; rhythmicFeel; harmonicTendency; sources; historical }`.
- `genreProfiles()`: static vector built once: historical entries wrap `genrePresets()` with family/feel/harmony text and metre 4/4; new entries defined in a table.
- `findGenreProfile(id)` -> `song.unknown_preset` on miss; `genreFamilies()`; `genreDescriptor(p)` (12 strings); `descriptorHamming(a, b)`; `profileRequest(p, seed)` builds a `ComposeRequest` with preset id, default tempo, metre, seed.
- `song.cpp::findPreset`: after scanning `genrePresets()`, scan new catalog entries (non-historical). No other song engine change.
- Form: inline `label:bars` specs (resolved by existing `parseForm`; energies from existing section-type table).
- Docs: `docs/guides/genre-profiles.md` (table of all profiles), research note in `docs/research/round2-musical-intelligence.md`.

## Oracles (tests)

- Independent descriptor recomputation in the test (re-derives the 12 fields from the raw preset fields, not via the library), compared to the library and then used for pairwise Hamming >= 4.
- Composition: validation, bars == sum(form bars), metre and bpm from the time map, track count == roles, every track non-empty, pitch/velocity bounds, same seed -> identical SMF bytes, seeds 1 and 2 -> different bytes, elapsed per compose < 20 s.
- Negative: unknown id -> `song.unknown_preset`; forbidden phrase list scan; historical `genrePresets()` size 10 with original ids.

## Project Structure

```text
include/midigenesis/generators/genre_profiles.h   (new)
src/generators/genre_profiles.cpp                 (new)
src/generators/song.cpp                           (findPreset fallback only)
tests/unit/test_genre_profiles.cpp                (new)
docs/guides/genre-profiles.md                     (new)
docs/research/round2-musical-intelligence.md      (section appended)
```

## Complexity Tracking

None.
