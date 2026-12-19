# Implementation Plan: industrial and metal presets; honest genre adherence

**Branch**: `feat/mg-3743-3763-genre-gen` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

Two presets are appended to the genre catalogue (`industrial_metal`, `metal`) with prompt aliases and weight profiles
derived from `rock`. Prompt resolution gains a fixed list of genre words that have no preset, each with suggested
presets; on a fallback it records the first such word. The fallback announcement names it ("did you mean ..."), and
prompt adherence adds one failed soft `genre` item with a `reason`. Earlier presets, their bytes and every output for
prompts without such a word are unchanged.

## Technical Context

**Language/Version**: C++20, CMake presets
**Primary Dependencies**: mg_core (src/generators, src/analysis, src/ai); Qt-free
**Storage**: none
**Testing**: CTest `core.genre_presets` and `core.preset_aliases` (updated counts, new cases), new
`core.genre_preset_industrial_mg3743` (planted prompts, adherence, seeds 1..8), new `cli.presets_unchanged_mg3743`
(seed-1 MIDI hashes of the 57 earlier presets recorded before the change)
**Target Platform**: Windows x64 of record; Linux, macOS development
**Project Type**: library + CLI
**Performance Goals**: prompt resolution of a 4000-character prompt stays under 50 ms (core.preset_aliases NFR)
**Constraints**: earlier presets byte-identical; the analysis profile name `industrial` (MG-3636) keeps resolving to
its own profile; no artist names in preset text
**Scale/Scope**: about six source files, two tests updated, two tests added, engines guide

## Constitution Check

- I C++/CMake only: PASS. II Qt-free deterministic core: PASS (fixed lists, fixed order). III modular engines: only
  registered engines and catalogued instruments: PASS. IV MIDI correctness: earlier preset bytes pinned by hash: PASS.
  V proportionate tests (own tests plus the touched preset tests): PASS. VI honest claims: presets are "general practice
  convention", no calibrated bands, no quality claim; adherence now reports what it did not satisfy: PASS.
  VII rights: no artist or work named (FR-008 forbidden-word check extended to the new presets): PASS.

## Project Structure

```text
src/generators/genre_profiles.cpp            two presets appended after trap
src/generators/preset_alias.cpp              synonyms; unmatched genre word list; resolution records the word
include/midigenesis/generators/preset_alias.h PresetResolution: unmatchedGenre, suggestions, otherUnmatched
src/analysis/analysis.cpp                    weight overrides (derived:rock); promptAdherence unmatched item
include/midigenesis/analysis/analysis.h      AdherenceItem::reason
src/analysis/adherence/brief_parse.cpp       "reason" key written only when non-empty
tests/core_standalone/genre_presets_check.cpp, preset_aliases_check.cpp   counts 57 -> 59 (earlier 57 unchanged)
tests/core_standalone/genre_preset_industrial_check.cpp (new), tests/cli/presets_unchanged.cmake (new) + hashes
docs/guides/engines.md                       preset rows, aliases, weight bases, genre words without a preset
```

## Design

1. Presets (research.md R1): appended after `trap` so every earlier index and every earlier compose is unchanged.
2. Aliases: synonyms "industrial", "industrial rock" -> industrial_metal; "heavy metal", "thrash", "thrash metal",
   "doom metal", "death metal", "nu metal" -> metal ("metal" and "industrial metal" come from the ids).
3. Unmatched words (research.md R2): after the matches are accepted, on a fallback, the prompt's words are scanned in
   order; a word on the list is recorded (first one in `unmatchedGenre` with its suggestions, later ones in
   `otherUnmatched`). The announcement becomes the old text plus `; "punk" names no preset (did you mean rock?)`.
4. Adherence: in promptAdherence, when the request has no genre, the resolution fell back and `unmatchedGenre` is set:
   item `genre`, requested `punk (no preset)`, actual `progressive_trance (default)`, soft, unsatisfied, reason
   `no preset matches "punk"; the default preset progressive_trance was used; did you mean rock?`.
5. JSON: the adherence item writer adds `"reason"` only when it is non-empty (contracts/adherence-genre-item.md).
6. Weights: overrides map gains `industrial_metal -> rock` and `metal -> rock`; lookup order is unchanged, and no
   preset is called `industrial`, so `weightProfileFor("industrial")` still returns MG-3636's profile.

## Complexity Tracking

None.
