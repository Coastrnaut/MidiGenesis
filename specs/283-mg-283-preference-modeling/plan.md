# Implementation Plan: MG-283 Preference modeling

**Branch**: `worktree-agent-a1d3e992cc6fb61ad` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/analysis/preference.h` and Qt-free `src/analysis/preference.cpp` (namespace `mg::pref`):
a local `PreferenceStore` of pairwise comparisons with provenance (user/synthetic) and genre context, genre ratings,
reset (all/genre), versioned export/import (`"upload": "never"`) and atomic local save/load; a bridge from MG-093
`ListeningSession` choices; `fitBradleyTerry` (Newton on the L2-penalized Bradley-Terry log-likelihood, ties as
half wins, centred strengths, standard errors from the inverse penalized information, connectivity and
sufficiency, data label); `rankCandidates` combining strengths and genre ratings; a labelled synthetic generator.
MG-094 `PreferenceModel` stays unchanged.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core: core Json, RandomStream, Result, `writeTextAtomic`/`readText`; analysis `listening.h`

**Storage**: a local JSON file at a caller-chosen path (schema `midigenesis.preferences` v1)

**Testing**: QtTest `test_preference_model`: two-item closed form (ln 3), tie symmetry, shrinkage with stronger penalty and finite separation, known-order recovery (Kendall tau >= 0.9, 8 items, 3 000 comparisons), insufficiency (none, few, disconnected), data labels (no data / user / synthetic / mixed), errors, genre filter, genre bonus ranking, store reset/export/import/save/load with key whitelist, A/B session bridge, determinism

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: 8-item, 3 000-comparison fit in milliseconds

**Constraints**: <= 300 items per fit, <= 100 000 comparisons, ids <= 128 chars, genres <= 64 chars, ratings -2..2

**Scale/Scope**: 1 header, 1 source, 1 test, docs (`docs/metrics/preferences.md`), research note

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: no network, local files only, deterministic fit |
| III Modular engines | Pass: new module; MG-094 unchanged |
| IV Locks | N/A (no composition edits) |
| V Test-first | Pass: red log `.autonomy/evidence/MG-283/red-phase-build.log` |
| VI Honest quality | Pass: synthetic-only fits labelled "not a human preference"; insufficiency reported; no human data claimed |
| VII Provenance, privacy | Pass: provenance per comparison; no upload; S039 cited |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/analysis/preference.h
src/analysis/preference.cpp
tests/unit/test_preference_model.cpp
docs/metrics/preferences.md
docs/research/round2-musical-intelligence.md   # + MG-283 note
```

## Complexity Tracking

None.
