# Implementation Plan: MG-251 Arrangement template catalog

**Branch**: `worktree-agent-aa44ac3a3bebcdf89` (spec dir `251-mg-251-arrangement-template-catalog`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free arrangement template catalog to `mg_core` (`mg::gen::arrangementTemplates()`): the 8 historical
MG-060 form templates (read through the unchanged `formTemplates()`/`formTemplate()`), followed by 100 new
templates in eight families (song 16, dance 18, jazz 12, classical 16, score 10, ambient 10, folk 8,
experimental 10) and 11 metres (2/4, 3/4, 4/4, 5/4, 7/4, 6/8, 7/8, 9/8, 11/8, 12/8, 13/8). Each new template is a
compact specification string (`label:bars:energy:ROLES,...`) parsed and validated at first use, with id, name,
family, aliases, metre, nominal tempo, declared duration window, description and source note. The song engine
resolves a new template id or alias wherever a form name is accepted, uses its explicit energy curve, and silences
a track in sections whose role list excludes the track's role. Tests first: counts, fields, metre/duration
coverage, compile of every template, duration window plus independent time-map cross-check, unique names and alias
resolution, structural distance >= 0.10 with closest pairs, deterministic composition respecting role lists,
typed errors, historical templates unchanged, doc coverage.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: `mg_core` song engine (`composeSong`, `planSections`, `formTemplate`, `parseForm`), `TimeMap`
**Storage**: none (static table); user doc `docs/guides/arrangement-templates.md`
**Testing**: new QtTest `test_arrangement_templates`; existing `test_song`, `test_generators`, `test_genre_profiles`, `core.*` unchanged
**Target Platform**: Windows 11 x64 (Debug, Release, Qt-free core)
**Performance Goals**: each compose < 20 s Debug (measured), whole test target < 300 s Debug
**Constraints**: no strategy changes; `rhythm_arrangement.cpp` (historical templates, strategy file) untouched; offline; deterministic
**Scale/Scope**: 100 new templates (108 total)

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| I Native Windows, Qt-free core | new `src/generators/arrangement_templates.cpp`, `include/midigenesis/generators/arrangement_templates.h`; small `song.cpp` integration | PASS |
| II Deterministic, offline | static data, seeded engine; no I/O | PASS |
| IV Verified MIDI correctness / bounded resources | <= 2048 bars, typed `gen.bad_template`; validation per composed song | PASS |
| V Test-first | red build recorded before the header exists | PASS (planned) |
| VI Honest claims | generic forms only, durations computed not asserted, no authenticity claims | PASS |
| VII Provenance | existing register ids (S017, S001, S020, S021, S048, S049, S052, S053, S054, S055, S059, S062) | PASS |
| Historical gates | `formTemplates()` / `formTemplate()` unchanged; presets unchanged; baselines unchanged | PASS |

Post-design re-check: PASS.

## Design

- `TemplateSection { label, type, bars, energy, std::vector<TrackRole> roles }`.
- `ArrangementTemplate { id, name, family, aliases, meterNumerator/Denominator, tempo, minMinutes, maxMinutes, sections, description, sources, historical }`.
- `arrangementTemplates()`: historical entries from `formTemplate(name)` (roles empty = all roles, metre 4/4, tempo of the MG-060 preset that uses the form, window = computed duration, i.e. not declared) then new entries parsed from the table; a parse error aborts catalog build with a typed failure surfaced by `validateArrangementCatalog()`.
- `parseTemplateSections(spec)` -> `Result<std::vector<TemplateSection>>` (`gen.bad_template` on empty item, bars outside 1..2048, energy outside 0..1, unknown role letter, duplicate label).
- `findArrangementTemplate(nameOrAlias)` -> `gen.unknown_form` on miss.
- `templateFormSections(t)` -> `std::vector<FormSection>` with explicit energies; `templateBeats(t)`, `templateMinutes(t, tempo)`.
- `templateDistance(a, b)` -> 4-component mean (spec US3/AC2).
- `song.cpp`: when the form name is not a historical template and not `label:bars`, resolve through `findArrangementTemplate`; after each track is generated, if a new template is in use, drop notes whose start lies in a section that excludes the track's role (before groove/humanize).

## Oracles (tests)

- Duration: formula in the test vs library vs `TimeMap::tickToSeconds(barToTick(total))` (independent route through the core time map) within 1 ms; window check.
- Distance: recomputed in the test from sections (own Levenshtein and curve sampling) and compared to the library; >= 0.10 for pairs with a new template.
- Role lists: compose with humanization off, then for every note find its section and check the role letter set.
- Negative: malformed specs (0 bars, 2049 bars, energy 1.5, letter `Z`, duplicate label, empty) -> `gen.bad_template`; unknown name -> `gen.unknown_form`; historical `formTemplate()` outputs unchanged (frozen copies in the test).

## Project Structure

```text
include/midigenesis/generators/arrangement_templates.h   (new)
src/generators/arrangement_templates.cpp                 (new)
src/generators/song.cpp                                  (form resolution + role mask)
tests/unit/test_arrangement_templates.cpp                (new)
docs/guides/arrangement-templates.md                     (new)
docs/research/round2-musical-intelligence.md             (section appended)
```

## Complexity Tracking

None.
